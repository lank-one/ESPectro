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

static WebServer gServer(MCP_AP_PORT);
static bool gActive = false;
static char gIp[20] = "192.168.4.1";

/* --- Credenciales WiFi STA guardadas en NVS (Fase A OTA pull) ------------- */
static Preferences gPrefs;
static String gStaSsid, gStaPass;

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
</style></head><body>
  <h1><span class="a">ESP</span><span class="b">ectro</span> <span class="c">// Companion</span></h1>
  <div class="sub">control de campo &middot; local-first &middot; <span style="color:var(--cyan)">v1.4</span></div>
  <div class="row">
    <button onclick="ping()">Ping</button>
    <button onclick="wifi()">WiFi scan</button>
  </div>
  <div class="row">
    <label>BLE segundos <input id="secs" type="number" value="5" min="1" max="30"></label>
    <button onclick="ble()">BLE scan</button>
  </div>
  <div id="status">listo.</div>
  <pre id="out">// resultados aqui</pre>
  <h3>Config WiFi</h3>
  <div class="sub">para actualizar online (OTA desde internet)</div>
  <input type="text" id="ssid" placeholder="Red WiFi (SSID)">
  <input type="password" id="wpass" placeholder="Contrase&ntilde;a">
  <button onclick="saveWifi()">Guardar WiFi</button>
  <div id="wifimsg" class="sub">&mdash;</div>
  <button id="pullbtn" onclick="pull()">Buscar actualizaci&oacute;n</button>
  <div id="pullmsg" class="sub">&mdash;</div>
  <h3>Firmware (OTA)</h3>
<input type="file" id="fw">
<button id="otabtn" onclick="flash()">Actualizar firmware</button>
<div id="otamsg"></div>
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
async function cmd(obj){
  st.textContent='enviando '+obj.cmd+'...';
  try{
    const r=await fetch('/cmd',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(obj)});
    const t=await r.text();
    let j; try{j=JSON.parse(t);}catch(e){out.textContent=t;st.textContent='respuesta no-JSON';return;}
    render(j); st.textContent='ok: '+obj.cmd;
  }catch(e){ st.textContent='error de red: '+e; }
}
function render(j){
  let head='';
  for(const k in j){ if(Array.isArray(j[k])) head='// '+k+': '+j[k].length+' resultados\n'; }
  out.textContent=head+JSON.stringify(j,null,2);
}
function ping(){cmd({cmd:'ping'});}
function wifi(){cmd({cmd:'wifi_scan'});}
function ble(){const s=parseInt(document.getElementById('secs').value)||5;cmd({cmd:'ble_scan',secs:s});}
async function loadWifi(){try{const r=await fetch('/wifi_get');const j=await r.json();document.getElementById('wifimsg').textContent=j.set?('Red guardada: '+j.ssid):'Sin red guardada';if(j.set)document.getElementById('ssid').value=j.ssid;}catch(e){document.getElementById('wifimsg').textContent='';}}
async function saveWifi(){const ssid=document.getElementById('ssid').value.trim();const pass=document.getElementById('wpass').value;const wm=document.getElementById('wifimsg');if(!ssid){wm.textContent='Pon un SSID';return;}wm.textContent='Guardando...';try{const r=await fetch('/wifi_save',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'ssid='+encodeURIComponent(ssid)+'&pass='+encodeURIComponent(pass)});const j=await r.json();wm.textContent=j.ok?('Guardado: '+ssid):('Error: '+(j.error||''));}catch(e){wm.textContent='error de red';}}
loadWifi();
async function pull(){const pm=document.getElementById('pullmsg');pm.textContent='Conectando a WiFi y buscando...';try{const r=await fetch('/ota_pull',{method:'POST'});const j=await r.json();pm.textContent=j.ok?'Actualizando...':('Error: '+(j.error||'')+(j.detail?(' ('+j.detail+')'):''));}catch(e){pm.textContent='Conexi\u00f3n cortada (si encontr\u00f3 update, est\u00e1 reiniciando \u2014 recon\u00e9ctate al AP)';}}
</script>
</body></html>)PAGE";

/* --- Handlers HTTP -------------------------------------------------------- */
static void handleRoot() {
  gServer.send_P(200, "text/html", PAGE_HTML);
}

static void handleCmd() {
  String body = gServer.arg("plain");
  body.trim();
  StringPrint cap;
  if (body.length() && body[0] == '{') {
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
    String e = String("{\"ok\":false,\"error\":\"update_fail\",\"detail\":\"") +
               jsonEsc(httpUpdate.getLastErrorString()) + "\"}";
    gServer.send(200, "application/json", e);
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
  strncpy(gIp, WiFi.softAPIP().toString().c_str(), sizeof(gIp) - 1);
  gIp[sizeof(gIp) - 1] = '\0';

  gServer.on("/", HTTP_GET, handleRoot);
  gServer.on("/cmd", HTTP_POST, handleCmd);
  gServer.on("/update", HTTP_POST, handleUpdateDone, handleUpdateUpload);
  gServer.on("/wifi_get", HTTP_GET, handleWifiGet);
  gServer.on("/wifi_save", HTTP_POST, handleWifiSave);
  gServer.on("/ota_pull", HTTP_POST, handleOtaPull);
  gServer.onNotFound(handleRoot);   // cualquier URL -> la pagina (amistoso con el movil)
  gServer.begin();
  gActive = true;
  return true;
}

void mcpApStop() {
  if (!gActive) return;
  gServer.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  gActive = false;
}

bool mcpApActive() { return gActive; }

void mcpApTick() {
  if (!gActive) return;
  gServer.handleClient();
}

const char* mcpApSsid() { return MCP_AP_SSID; }
const char* mcpApPass() { return MCP_AP_PASS; }
const char* mcpApIp()   { return gIp; }
const char* mcpStaSsid() { return gStaSsid.c_str(); }
const char* mcpStaPass() { return gStaPass.c_str(); }
