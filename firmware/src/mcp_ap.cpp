/* ============================================================================
   ESPectro — Companion AP (SoftAP + servidor web)
   Reutiliza el despachador compartido mcpHandleLine() de mcp_api.
   Servidor HTTP sincrono del core ESP32 (WebServer), sin dependencias nuevas.
   ============================================================================ */

#include "mcp_ap.h"
#include "mcp_api.h"      // mcpHandleLine
#include <WiFi.h>
#include <WebServer.h>

static WebServer gServer(MCP_AP_PORT);
static bool gActive = false;
static char gIp[20] = "192.168.4.1";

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
  :root{--bg:#0d0d0d;--fg:#f5f500;--mut:#8a8a1a;--card:#161616;--ok:#39ff14;--err:#ff3b3b;}
  *{box-sizing:border-box;font-family:ui-monospace,Menlo,Consolas,monospace;}
  body{margin:0;background:var(--bg);color:#e8e8e8;padding:14px;}
  h1{color:var(--fg);font-size:20px;margin:0 0 2px;letter-spacing:1px;}
  .sub{color:var(--mut);font-size:12px;margin-bottom:14px;}
  .row{display:flex;gap:8px;flex-wrap:wrap;margin-bottom:10px;}
  button{flex:1;min-width:90px;background:var(--card);color:var(--fg);
    border:1px solid var(--fg);border-radius:8px;padding:12px;font-size:15px;cursor:pointer;}
  button:active{background:var(--fg);color:#000;}
  label{font-size:12px;color:var(--mut);}
  input{width:60px;background:var(--card);color:#e8e8e8;border:1px solid var(--mut);
    border-radius:6px;padding:8px;font-size:15px;}
  #status{font-size:12px;margin:6px 0;color:var(--mut);min-height:16px;}
  pre{background:var(--card);border:1px solid #333;border-radius:8px;padding:10px;
    font-size:12px;white-space:pre-wrap;word-break:break-word;max-height:55vh;overflow:auto;}
</style></head><body>
  <h1>ESPectro // Companion</h1>
  <div class="sub">control de campo &middot; local-first</div>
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

/* --- API ----------------------------------------------------------------- */
bool mcpApStart() {
  if (gActive) return true;
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(MCP_AP_SSID, MCP_AP_PASS)) return false;
  delay(100);
  strncpy(gIp, WiFi.softAPIP().toString().c_str(), sizeof(gIp) - 1);
  gIp[sizeof(gIp) - 1] = '\0';

  gServer.on("/", HTTP_GET, handleRoot);
  gServer.on("/cmd", HTTP_POST, handleCmd);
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
