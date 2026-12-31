/* ============================================================================
   ESPectro — Companion AP (SoftAP + servidor web)
   Reutiliza el despachador compartido mcpHandleLine() de mcp_api.
   Servidor HTTP sincrono del core ESP32 (WebServer), sin dependencias nuevas.
   ============================================================================ */

#include "mcp_ap.h"
#include "mcp_api.h"      // mcpHandleLine
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <Preferences.h>
#include <HTTPUpdate.h>
#include <WiFiClientSecure.h>
#include "web_icon.h"      // icono PWA (ICON_PNG / ICON_PNG_LEN)
#include <DNSServer.h>      // captive portal
#include <SD.h>             // descarga de capturas IR
void companionNotice(const char* cmd);   // definida en settings.cpp (feedback OLED)

static WebServer gServer(MCP_AP_PORT);
static DNSServer gDns;                 // DNS captivo (redirige todo al AP)
static bool gActive = false;
static char gIp[20] = "192.168.4.1";

/* --- Credenciales WiFi STA guardadas en NVS (Fase A OTA pull) ------------- */
static Preferences gPrefs;
static String gStaSsid, gStaPass;
static char gLastCmd[20] = "";   // ultimo comando recibido por el Companion (feedback OLED)
static uint32_t gLastCmdAt = 0;

static void loadStaCreds() {
  gPrefs.begin("espectro", true);                 // solo lectura
  gStaSsid = gPrefs.getString("sta_ssid", "");
  gStaPass = gPrefs.getString("sta_pass", "");
  gPrefs.end();
}
static void saveStaCreds(const String& ssid, const String& pass) {
  gPrefs.begin("espectro", false);                // lectura/escritura
  gPrefs.putString("sta_ssid", ssid);
  gPrefs.putString("sta_pass", pass);
  gPrefs.end();
  gStaSsid = ssid; gStaPass = pass;
}
static String jsonEsc(const String& in) {
  String o; for (size_t i=0;i<in.length();i++){char c=in[i]; if(c=='"'||c=='\\'){o+='\\';} o+=c;} return o;
}

/* --- Print que captura la respuesta de mcpHandleLine en un String --------- */
class StringPrint : public Print {
public:
  String s;
  size_t write(uint8_t c) override { s += (char)c; return 1; }
  size_t write(const uint8_t* buf, size_t n) override {
    for (size_t i = 0; i < n; i++) s += (char)buf[i];
    return n;
  }
};

/* --- Pagina web (servida desde el propio dispositivo) --------------------- */
static const char PAGE_HTML[] PROGMEM = R"PAGE(<!DOCTYPE html>
<html lang="es"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESPectro Companion</title>
<link rel="manifest" href="/manifest.json">
<link rel="icon" href="/icon.png">
<link rel="apple-touch-icon" href="/icon.png">
<meta name="theme-color" content="#0a0a12">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<meta name="apple-mobile-web-app-title" content="ESPectro">
<style>
  :root{--bg:#0b0b12;--purple:#c02dff;--cyan:#23e3e3;--fg:#ece8f5;--mut:#7d769b;--card:#15121f;--ok:#23e3e3;--err:#ff4d6d;--line:#2a2440;}
  *{box-sizing:border-box;font-family:ui-monospace,Menlo,Consolas,monospace;}
  body{margin:0;background:radial-gradient(900px 380px at 75% -12%,#1c1033 0%,var(--bg) 60%);color:var(--fg);padding:14px;}
  h1{font-size:20px;margin:0 0 2px;letter-spacing:1px;font-weight:800;}
  h1 .a{color:var(--purple);} h1 .b{color:var(--cyan);} h1 .c{color:var(--mut);font-weight:400;}
  .sub{color:var(--mut);font-size:12px;margin-bottom:14px;}
  h3{color:var(--cyan);font-size:12px;letter-spacing:1px;text-transform:uppercase;margin:18px 0 8px;border-top:1px solid var(--line);padding-top:12px;}
  .row{display:flex;gap:8px;flex-wrap:wrap;margin-bottom:10px;}
  button{flex:1;min-width:90px;background:var(--card);color:var(--cyan);border:1px solid var(--cyan);border-radius:8px;padding:12px;font-size:15px;cursor:pointer;transition:.12s;}
  button:active{background:var(--cyan);color:#06121a;box-shadow:0 0 12px var(--cyan);}
  #otabtn,#pullbtn{color:var(--purple);border-color:var(--purple);}
  #otabtn:active,#pullbtn:active{background:var(--purple);color:#140019;box-shadow:0 0 12px var(--purple);}
  label{font-size:12px;color:var(--mut);}
  input[type=number]{width:64px;background:var(--card);color:var(--fg);border:1px solid var(--line);border-radius:6px;padding:8px;font-size:15px;}
  input[type=file]{width:100%;color:var(--mut);font-size:12px;background:var(--card);border:1px solid var(--line);border-radius:6px;padding:8px;margin-bottom:8px;}
  input[type=text],input[type=password]{width:100%;background:var(--card);color:var(--fg);border:1px solid var(--line);border-radius:6px;padding:10px;font-size:15px;margin-bottom:8px;}
  #status{font-size:12px;margin:6px 0;color:var(--mut);min-height:16px;}
  #otamsg{font-size:12px;color:var(--mut);min-height:16px;margin-top:4px;}
  pre{background:var(--card);border:1px solid var(--line);border-radius:8px;padding:10px;font-size:12px;white-space:pre-wrap;word-break:break-word;max-height:55vh;overflow:auto;}
  pre{min-height:42vh;}
  .tabs{display:flex;gap:4px;margin:4px 0 8px;}
  .tab{flex:1;background:var(--card);color:var(--mut);border:1px solid var(--line);border-radius:8px 8px 0 0;padding:9px 4px;font-size:13px;cursor:pointer;}
  .tab.active{color:var(--cyan);border-color:var(--cyan);}
  .panel{display:none;} .panel.active{display:block;}
  details{margin-top:14px;border-top:1px solid var(--line);}
  summary{cursor:pointer;color:var(--cyan);font-size:12px;letter-spacing:1px;text-transform:uppercase;padding:12px 0;list-style:none;}
  summary::-webkit-details-marker{display:none;}
  h4{color:var(--mut);font-size:12px;margin:12px 0 6px;}
  .pwrap{position:relative;margin-bottom:8px;}
  .pwrap input[type=password]{margin-bottom:0;padding-right:46px;}
  .eye{position:absolute;right:4px;top:0;bottom:0;display:flex;align-items:center;width:auto;min-width:0;flex:none;margin:0;padding:0 12px;background:transparent;border:0;color:var(--mut);font-size:18px;cursor:pointer;}
  .eye:active{background:transparent;color:var(--cyan);box-shadow:none;}
  .statusbox{margin-top:2px;}
  .srow{display:flex;justify-content:space-between;gap:10px;padding:7px 2px;border-bottom:1px solid var(--line);font-size:13px;}
  .srow span{color:var(--mut);} .srow b{color:var(--fg);font-weight:600;text-align:right;word-break:break-word;}
  .conbar{display:flex;justify-content:space-between;align-items:center;margin:4px 0;}
  .conbar span{color:var(--mut);font-size:11px;letter-spacing:1px;text-transform:uppercase;}
  .miniclr{flex:none;width:auto;min-width:0;padding:5px 12px;font-size:12px;}
  .irhdr{color:var(--cyan);font-size:12px;margin:8px 0 4px;}
  .irhdr .bk{cursor:pointer;color:var(--purple);}
  .irfile{display:flex;justify-content:space-between;align-items:center;gap:8px;padding:6px 2px;border-bottom:1px solid var(--line);}
  .irname{font-size:13px;color:var(--fg);cursor:pointer;word-break:break-word;flex:1;}
  .iracts{display:flex;gap:4px;flex:none;}
  .ico{flex:none;width:auto;min-width:0;padding:5px 10px;font-size:14px;}
  .snd{flex:none;width:auto;min-width:0;padding:5px 12px;font-size:12px;}
</style></head><body>
  <h1><span class="a">ESP</span><span class="b">ectro</span> <span class="c">// Companion</span></h1>
  <div class="sub">control de campo &middot; local-first &middot; <span style="color:var(--cyan)">v1.7</span></div>
  <div class="tabs">
    <button class="tab active" data-t="sys"  onclick="tab('sys')">Sistema</button>
    <button class="tab"        data-t="wifi" onclick="tab('wifi')">WiFi</button>
    <button class="tab"        data-t="ble"  onclick="tab('ble')">BLE</button>
    <button class="tab"        data-t="ir"   onclick="tab('ir')">IR</button>
  </div>

  <div class="panel active" data-p="sys">
    <div class="row">
      <button onclick="ping()">Ping</button>
      <button onclick="estado()">Estado</button>
    </div>
    <div id="statusbox" class="statusbox"></div>
  </div>

  <div class="panel" data-p="wifi">
    <div class="row">
      <button onclick="cmd({cmd:'wifi_scan'})">Scan</button>
      <button onclick="cmd({cmd:'wifi_start'})">Start</button>
      <button onclick="cmd({cmd:'wifi_stop'})">Stop</button>
    </div>
  </div>

  <div class="panel" data-p="ble">
    <div class="row">
      <label>seg <input id="secs" type="number" value="5" min="1" max="30"></label>
      <button onclick="ble()">Scan</button>
    </div>
    <div class="row">
      <input type="text" id="btmac" placeholder="MAC (AA:BB:..)">
      <button onclick="bleTrack()">Track</button>
    </div>
  </div>

  <div class="panel" data-p="ir">
    <div class="row">
      <button onclick="irFiles('/infrared')">Capturas</button>
      <button onclick="irFiles('/infrared/assets')">Stock</button>
      <button onclick="cmd({cmd:'ir_tvbgone'})">TV-B-Gone</button>
    </div>
    <div class="row">
      <label>grabar seg <input id="irsec" type="number" value="8" min="1" max="30"></label>
      <button onclick="irCapture()">Grabar</button>
    </div>
    <div id="irbrowser"></div>
  </div>

  <div id="status">listo.</div>
  <div class="conbar"><span>Consola</span><button class="miniclr" onclick="clearLog()">Limpiar</button></div>
  <pre id="out">// consola &mdash; comandos y respuestas apareceran aqui</pre>
  <details>
    <summary>&#9881; Firmware y ajustes</summary>
    <div class="sub">Firmware actual: <span style="color:var(--cyan)">v1.7</span></div>
    <h4>WiFi para actualizar online</h4>
    <input type="text" id="ssid" placeholder="Red WiFi (SSID)">
    <div class="pwrap">
      <input type="password" id="wpass" placeholder="Contrase&ntilde;a">
      <button type="button" class="eye" onclick="togglePw()" aria-label="Mostrar contrase&ntilde;a">&#128065;</button>
    </div>
    <button onclick="saveWifi()">Guardar WiFi</button>
    <div id="wifimsg" class="sub">&mdash;</div>
    <button id="pullbtn" onclick="pull()">Buscar actualizaci&oacute;n</button>
    <div id="pullmsg" class="sub">&mdash;</div>
    <h4>Actualizar por archivo (.bin)</h4>
    <input type="file" id="fw">
    <button id="otabtn" onclick="flash()">Actualizar firmware</button>
    <div id="otamsg"></div>
  </details>
<script>
function flash(){
  var f=document.getElementById('fw').files[0];
  if(!f){otaOut('Elige un .bin primero');return;}
  var fd=new FormData(); fd.append('firmware',f,f.name);
  var x=new XMLHttpRequest();
  x.open('POST','/update');
  x.upload.onprogress=function(e){ if(e.lengthComputable) otaOut('Subiendo '+Math.round(e.loaded/e.total*100)+'%'); };
  x.onload=function(){ otaOut(x.responseText); };
  x.onerror=function(){ otaOut('Conexión cortada (suele ser el reinicio, es normal si subió al 100%)'); };
  x.send(fd);
}
function otaOut(t){document.getElementById('otamsg').textContent=t;}
</script>
<script>
const out=document.getElementById('out'), st=document.getElementById('status');
function logLine(s){const ts=new Date().toLocaleTimeString();out.textContent+=ts+' '+s+'\n';const L=out.textContent.split('\n');if(L.length>400)out.textContent=L.slice(-400).join('\n');out.scrollTop=out.scrollHeight;}
function clearLog(){out.textContent='';}
function logResponse(j){
  if(j.ok===false){logLine('\u2717 '+(j.error||'error')+(j.detail?(' ('+j.detail+')'):''));return;}
  let arrK=null;for(const k in j){if(Array.isArray(j[k]))arrK=k;}
  if(arrK){logLine('\u2039 '+arrK+': '+j[arrK].length+' resultados');j[arrK].forEach(it=>logLine('   '+(typeof it==='object'?JSON.stringify(it):it)));}
  else{logLine('\u2039 ok'+(j.cmd?(' \u00b7 '+j.cmd):''));}
}
async function cmd(obj){
  st.textContent='enviando '+obj.cmd+'...';
  const extra=Object.entries(obj).filter(([k])=>k!=='cmd').map(([k,v])=>k+'='+v).join(' ');
  logLine('\u203a '+obj.cmd+(extra?(' '+extra):''));
  try{
    const r=await fetch('/cmd',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(obj)});
    const t=await r.text();
    let j; try{j=JSON.parse(t);}catch(e){logLine('\u2039 '+t);st.textContent='respuesta no-JSON';return;}
    logResponse(j); st.textContent='ok: '+obj.cmd;
  }catch(e){ logLine('\u2717 error de red: '+e); st.textContent='error de red'; }
}
function ping(){cmd({cmd:'ping'});}
function togglePw(){var p=document.getElementById('wpass');p.type=(p.type==='password'?'text':'password');}
async function estado(){const b=document.getElementById('statusbox');b.innerHTML='<div class="srow">cargando...</div>';try{const r=await fetch('/cmd',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({cmd:'status'})});const j=await r.json();const up=j.uptime_s||0;const upm=Math.floor(up/3600)+'h '+Math.floor((up%3600)/60)+'m '+(up%60)+'s';const kb=x=>Math.round((x||0)/1024)+' KB';const dot=v=>'<span style="color:'+(v?'var(--ok)':'var(--err)')+'">\u25cf</span> ';const rows=[['Firmware',j.fw||'?'],['Uptime',upm],['Heap libre',kb(j.heap_free)+' / '+kb(j.heap_size)],['IP del AP',j.ap_ip||'?'],['Clientes',(j.clients!=null?j.clients:'?')],['WiFi',dot(j.sta)+(j.sta?(j.sta_ssid+' \u00b7 '+j.sta_ip+' \u00b7 '+j.rssi+' dBm'):'desconectado')],['SD',dot(j.sd)+(j.sd?'OK':'no detectada')]];b.innerHTML=rows.map(x=>'<div class="srow"><span>'+x[0]+'</span><b>'+x[1]+'</b></div>').join('');}catch(e){b.innerHTML='<div class="srow">error leyendo estado</div>';}}
function tab(t){document.querySelectorAll('.tab').forEach(e=>e.classList.toggle('active',e.dataset.t===t));document.querySelectorAll('.panel').forEach(e=>e.classList.toggle('active',e.dataset.p===t));}
let irDir='/infrared';
async function irPost(o){const r=await fetch('/cmd',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(o)});return r.json();}
async function irFiles(d){irDir=d;const b=document.getElementById('irbrowser');b.innerHTML='<div class="irhdr">cargando '+d+'...</div>';try{const j=await irPost({cmd:'ir_list',dir:d});const fs=j.files||[];if(!fs.length){b.innerHTML='<div class="irhdr">'+d+' (vacio)</div>';return;}b.innerHTML='<div class="irhdr">'+d+' \u00b7 '+fs.length+' archivos</div>'+fs.map(f=>'<div class="irfile"><span class="irname" onclick="irOpen(\''+f+'\')">\ud83d\udcc1 '+f+'</span><span class="iracts"><button class="ico" onclick="irRen(\''+f+'\')">\u270f</button><button class="ico" onclick="irDl(\''+f+'\')">\u2b07</button><button class="ico" onclick="irDel(\''+f+'\')">\ud83d\uddd1</button></span></div>').join('');}catch(e){b.innerHTML='<div class="irhdr">error</div>';}}
async function irOpen(f){const b=document.getElementById('irbrowser');b.innerHTML='<div class="irhdr">abriendo '+f+'...</div>';try{const j=await irPost({cmd:'ir_list',dir:irDir,file:f});const s=j.signals||[];let h='<div class="irhdr"><span class="bk" onclick="irFiles(irDir)">\u2039 volver</span> \u00b7 '+f+'</div>';h+=s.length?s.map(x=>'<div class="irfile"><span class="irname">\ud83d\udce1 '+x.name+'</span><span class="iracts"><button class="ico" onclick="irRenSig(\''+f+'\','+x.i+')">\u270f</button><button class="ico snd" onclick="irPlay(\''+f+'\','+x.i+')">\u25b6</button></span></div>').join(''):'<div class="irhdr">sin se\u00f1ales</div>';b.innerHTML=h;}catch(e){b.innerHTML='<div class="irhdr">error</div>';}}
function irPlay(f,i){cmd({cmd:'ir_send',dir:irDir,file:f,index:i});}
function irDel(f){if(!confirm('Borrar '+f+' ?'))return;cmd({cmd:'ir_delete',dir:irDir,file:f}).then(function(){irFiles(irDir);});}
function irDl(f){window.open('/ir_get?dir='+encodeURIComponent(irDir)+'&file='+encodeURIComponent(f),'_blank');}
function irRen(f){var n=prompt('Nuevo nombre del archivo (sin .ir):', f.replace(/\.ir$/,''));if(!n)return;cmd({cmd:'ir_rename',dir:irDir,file:f,name:n}).then(function(){irFiles(irDir);});}
function irRenSig(f,i){var n=prompt('Nuevo nombre de la se\u00f1al:');if(!n)return;cmd({cmd:'ir_rename_signal',dir:irDir,file:f,index:i,name:n}).then(function(){irOpen(f);});}
function wifi(){cmd({cmd:'wifi_scan'});}
function ble(){const s=parseInt(document.getElementById('secs').value)||5;cmd({cmd:'ble_scan',secs:s});}
function bleTrack(){const m=document.getElementById('btmac').value.trim();const s=parseInt(document.getElementById('secs').value)||5;if(!m){st.textContent='pon una MAC';return;}cmd({cmd:'ble_track',mac:m,secs:s});}
function irRead(){const s=parseInt(document.getElementById('irsec').value)||8;cmd({cmd:'ir_read',seconds:s});}
async function irCapture(){var fn=prompt('Guardar en archivo (ej: Philips):','');if(fn===null)return;var sn=prompt('Nombre de la se\u00f1al (ej: POWER):','Signal');if(sn===null)return;var sec=parseInt(document.getElementById('irsec').value)||8;st.textContent='grabando '+sec+'s... apunta el mando al receptor negro';logLine('\u203a ir_capture file='+fn+' name='+sn);try{const r=await fetch('/cmd',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({cmd:'ir_capture',file:fn,name:sn,seconds:sec})});const j=await r.json();if(j.ok){logLine('\u2039 guardado: '+(j.file||''));irFiles('/infrared');}else{logLine('\u2717 '+(j.error||'fallo'));}st.textContent=j.ok?'captura guardada':'captura fallida';}catch(e){logLine('\u2717 error de red');st.textContent='error';}}
function irSend(){const n=document.getElementById('irname').value.trim();if(!n){st.textContent='pon un nombre de captura';return;}cmd({cmd:'ir_send',name:n});}
async function loadWifi(){try{const r=await fetch('/wifi_get');const j=await r.json();document.getElementById('wifimsg').textContent=j.set?('Red guardada: '+j.ssid):'Sin red guardada';if(j.set)document.getElementById('ssid').value=j.ssid;}catch(e){document.getElementById('wifimsg').textContent='';}}
async function saveWifi(){const ssid=document.getElementById('ssid').value.trim();const pass=document.getElementById('wpass').value;const wm=document.getElementById('wifimsg');if(!ssid){wm.textContent='Pon un SSID';return;}wm.textContent='Guardando...';try{const r=await fetch('/wifi_save',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'ssid='+encodeURIComponent(ssid)+'&pass='+encodeURIComponent(pass)});const j=await r.json();wm.textContent=j.ok?('Guardado: '+ssid):('Error: '+(j.error||''));}catch(e){wm.textContent='error de red';}}
loadWifi();
async function pull(){const pm=document.getElementById('pullmsg');pm.textContent='Conectando a WiFi y buscando...';const MSG={sin_wifi:'Configura primero el WiFi',no_conecta_wifi:'No se pudo conectar al WiFi',sin_release:'No hay actualizaci\u00f3n disponible',sin_updates:'Ya tienes la \u00faltima versi\u00f3n',update_fail:'Fallo al actualizar'};try{const r=await fetch('/ota_pull',{method:'POST'});const j=await r.json();if(j.ok){pm.textContent='Actualizando...';}else{var m=MSG[j.error]||('Error: '+(j.error||''));if(j.error==='update_fail'&&j.detail)m+=' ('+j.detail+')';pm.textContent=m;}}catch(e){pm.textContent='Conexi\u00f3n cortada (si encontr\u00f3 update, est\u00e1 reiniciando \u2014 recon\u00e9ctate al AP)';}}
</script>
</body></html>)PAGE";

/* --- Handlers HTTP -------------------------------------------------------- */
static void handleRoot() {
  gServer.send_P(200, "text/html", PAGE_HTML);
}

// Captive portal: redirige cualquier host/ruta desconocida al portal (dispara el aviso del movil)
static void handleCaptive() {
  gServer.sendHeader("Location", String("http://") + gIp + "/", true);
  gServer.send(302, "text/plain", "");
}

static void handleCmd() {
  String body = gServer.arg("plain");
  body.trim();
  StringPrint cap;
  if (body.length() && body[0] == '{') {
    // feedback OLED: guarda el nombre del comando para mostrarlo en la pantalla del device
    int p = body.indexOf("\"cmd\"");
    if (p >= 0) {
      int c = body.indexOf(':', p);
      int q1 = (c >= 0) ? body.indexOf('"', c + 1) : -1;
      int q2 = (q1 >= 0) ? body.indexOf('"', q1 + 1) : -1;
      if (q1 >= 0 && q2 > q1) {
        body.substring(q1 + 1, q2).toCharArray(gLastCmd, sizeof(gLastCmd));
        gLastCmdAt = millis();
        companionNotice(gLastCmd);   // pinta el aviso ANTES de ejecutar (comandos lentos)
      }
    }
    mcpHandleLine(body.c_str(), cap);
  }
  if (cap.s.length() == 0) cap.s = "{\"ok\":false,\"error\":\"comando_vacio\"}\n";
  gServer.send(200, "application/json", cap.s);
}

// --- OTA (recibe .bin y flashea) ---
static void handleUpdateDone(){
  bool ok = !Update.hasError();
  gServer.sendHeader("Connection","close");
  gServer.send(200,"application/json",
    ok ? "{\"ok\":true,\"cmd\":\"ota\",\"msg\":\"flash ok, reiniciando\"}"
       : "{\"ok\":false,\"cmd\":\"ota\",\"error\":\"fallo al flashear\"}");
  delay(400);
  if(ok) ESP.restart();
}

static void handleUpdateUpload(){
  HTTPUpload& up = gServer.upload();
  if(up.status == UPLOAD_FILE_START){
    if(!Update.begin(UPDATE_SIZE_UNKNOWN)) Update.printError(Serial);
  } else if(up.status == UPLOAD_FILE_WRITE){
    if(Update.write(up.buf, up.currentSize) != up.currentSize) Update.printError(Serial);
  } else if(up.status == UPLOAD_FILE_END){
    if(!Update.end(true)) Update.printError(Serial);
  }
}

/* --- Config WiFi (Fase A) ------------------------------------------------ */
static void handleWifiGet() {
  String j = String("{\"set\":") + (gStaSsid.length() ? "true" : "false") +
             ",\"ssid\":\"" + jsonEsc(gStaSsid) + "\"}";
  gServer.send(200, "application/json", j);
}
static void handleWifiSave() {
  String ssid = gServer.arg("ssid"); ssid.trim();
  String pass = gServer.arg("pass");
  if (ssid.length() == 0) {
    gServer.send(200, "application/json", "{\"ok\":false,\"error\":\"ssid_vacio\"}");
    return;
  }
  saveStaCreds(ssid, pass);
  gServer.send(200, "application/json", "{\"ok\":true,\"msg\":\"wifi_guardado\"}");
}

static void backToAp() {
  WiFi.disconnect(true);                 // suelta la STA
  WiFi.mode(WIFI_AP);
  WiFi.softAP(MCP_AP_SSID, MCP_AP_PASS); // re-asegura el AP del Companion
}

/* --- OTA pull (Fase B): descarga el .bin del ultimo Release y flashea ----- */
static void handleOtaPull() {
  if (gStaSsid.length() == 0) {
    gServer.send(200, "application/json", "{\"ok\":false,\"error\":\"sin_wifi\"}");
    return;
  }
  WiFi.mode(WIFI_AP_STA);                 // mantiene el AP y ademas conecta como STA
  WiFi.begin(gStaSsid.c_str(), gStaPass.c_str());
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(250);
  if (WiFi.status() != WL_CONNECTED) {
    gServer.send(200, "application/json", "{\"ok\":false,\"error\":\"no_conecta_wifi\"}");
    backToAp();
    return;
  }
  WiFiClientSecure client;
  client.setInsecure(); // NOTA SEGURIDAD: sin validar cert (riesgo MITM en red local). TODO: CA bundle al probar en HW.
  httpUpdate.rebootOnUpdate(true);
  httpUpdate.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS); // GitHub -> CDN (302)
  t_httpUpdate_return ret = httpUpdate.update(client, OTA_URL);
  if (ret == HTTP_UPDATE_FAILED) {
    String det = httpUpdate.getLastErrorString();
    if (det.indexOf("404") >= 0 || det.indexOf("Not Found") >= 0) {
      gServer.send(200, "application/json", "{\"ok\":false,\"error\":\"sin_release\"}");  // no hay firmware.bin publicado
    } else {
      String e = String("{\"ok\":false,\"error\":\"update_fail\",\"detail\":\"") +
                 jsonEsc(det) + "\"}";
      gServer.send(200, "application/json", e);
    }
    backToAp();
  } else if (ret == HTTP_UPDATE_NO_UPDATES) {
    gServer.send(200, "application/json", "{\"ok\":false,\"error\":\"sin_updates\"}");
    backToAp();
  }
  // HTTP_UPDATE_OK -> reinicia solo (rebootOnUpdate), la conexion se corta
}

/* --- API ----------------------------------------------------------------- */
bool mcpApStart() {
  if (gActive) return true;
  loadStaCreds();
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(MCP_AP_SSID, MCP_AP_PASS)) return false;
  delay(100);
  gDns.setTTL(0);
  gDns.start(53, "*", WiFi.softAPIP());   // captive portal: cualquier dominio -> AP
  strncpy(gIp, WiFi.softAPIP().toString().c_str(), sizeof(gIp) - 1);
  gIp[sizeof(gIp) - 1] = '\0';

  gServer.on("/", HTTP_GET, handleRoot);
  gServer.on("/cmd", HTTP_POST, handleCmd);
  gServer.on("/update", HTTP_POST, handleUpdateDone, handleUpdateUpload);
  gServer.on("/wifi_get", HTTP_GET, handleWifiGet);
  gServer.on("/wifi_save", HTTP_POST, handleWifiSave);
  gServer.on("/ota_pull", HTTP_POST, handleOtaPull);
  gServer.on("/icon.png", HTTP_GET, [](){
    gServer.sendHeader("Cache-Control", "max-age=604800");
    gServer.send_P(200, "image/png", (const char*)ICON_PNG, ICON_PNG_LEN);
  });
  gServer.on("/manifest.json", HTTP_GET, [](){
    gServer.send(200, "application/manifest+json",
      "{\"name\":\"ESPectro Companion\",\"short_name\":\"ESPectro\","
      "\"start_url\":\"/\",\"scope\":\"/\",\"display\":\"standalone\","
      "\"background_color\":\"#0a0a12\",\"theme_color\":\"#0a0a12\","
      "\"icons\":[{\"src\":\"/icon.png\",\"sizes\":\"192x192\","
      "\"type\":\"image/png\",\"purpose\":\"any maskable\"}]}");
  });
  gServer.on("/ir_get", HTTP_GET, [](){
    String dir = gServer.hasArg("dir") ? gServer.arg("dir") : String("/infrared");
    String file = gServer.arg("file");
    if (!file.length() || file.indexOf("..") >= 0) { gServer.send(400, "text/plain", "bad file"); return; }
    File f = SD.open(dir + "/" + file, FILE_READ);
    if (!f) { gServer.send(404, "text/plain", "no encontrado"); return; }
    gServer.sendHeader("Content-Disposition", "attachment; filename=\"" + file + "\"");
    gServer.streamFile(f, "text/plain");
    f.close();
  });
  gServer.onNotFound(handleCaptive);   // captive portal: redirige al portal
  gServer.begin();
  gActive = true;
  return true;
}

void mcpApStop() {
  if (!gActive) return;
  gServer.stop();
  gDns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  gActive = false;
}

bool mcpApActive() { return gActive; }

void mcpApTick() {
  if (!gActive) return;
  gDns.processNextRequest();
  gServer.handleClient();
}

const char* mcpApSsid() { return MCP_AP_SSID; }
const char* mcpApPass() { return MCP_AP_PASS; }
const char* mcpApIp()   { return gIp; }
const char* mcpApLastCmd()  { return gLastCmd; }
uint32_t    mcpApLastCmdAt() { return gLastCmdAt; }
int         mcpApClients()   { return WiFi.softAPgetStationNum(); }
const char* mcpStaSsid() { return gStaSsid.c_str(); }
const char* mcpStaPass() { return gStaPass.c_str(); }
