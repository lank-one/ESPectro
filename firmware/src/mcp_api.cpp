/* ============================================================================
   ESPectro — API de comandos (despachador compartido USB + WiFi)
   Comandos: ping, ble_scan, wifi_start, wifi_stop.
   Requiere ArduinoJson (platformio.ini -> lib_deps: bblanchon/ArduinoJson@^7).
   ============================================================================ */

#include "mcp_api.h"
#include "mcp_wifi.h"
#include "ble_scan.h"
#include <ArduinoJson.h>
#include <NimBLEDevice.h>
#include <WiFi.h>

#define FW_VERSION "espectro-mcp-1.7"
extern bool sdCardReady;   // definido en main.cpp

/* --------------------------- lector de líneas USB ------------------------ */
static char   lineBuf[512];
static size_t lineLen = 0;

// --- Puente IR (implementado en infrared.cpp) ---
void mcpIrInit();
void mcpIrList(const String& dir, const String& file, Print& out);
bool mcpIrSend(const String& dir, const String& file, const String& name, int index, Print& out);
void mcpIrRead(uint32_t timeoutMs, Print& out);
bool mcpIrDelete(const String& dir, const String& file, Print& out);
bool mcpIrRename(const String& dir, const String& file, const String& newname, Print& out);
bool mcpIrRenameSignal(const String& dir, const String& file, int index, const String& newname, Print& out);
void mcpIrCapture(const String& file, const String& name, uint32_t timeoutMs, Print& out);
void mcpIrTvBGone(Print& out);

/* ------------------------------ comandos --------------------------------- */
static void cmdPing(Print& out) {
  JsonDocument res;
  res["ok"] = true; res["cmd"] = "ping";
  res["device"] = "ESPectro"; res["fw"] = FW_VERSION;
  serializeJson(res, out); out.println();
}

static void cmdStatus(Print& out) {
  JsonDocument res;
  res["ok"] = true; res["cmd"] = "status";
  res["device"] = "ESPectro"; res["fw"] = FW_VERSION;
  res["uptime_s"] = (uint32_t)(millis() / 1000);
  res["heap_free"] = ESP.getFreeHeap();
  res["heap_size"] = ESP.getHeapSize();
  res["ap_ip"]   = WiFi.softAPIP().toString();
  res["clients"] = WiFi.softAPgetStationNum();
  bool sta = (WiFi.status() == WL_CONNECTED);
  res["sta"] = sta;
  res["sta_ssid"] = sta ? WiFi.SSID() : String("");
  res["sta_ip"]   = sta ? WiFi.localIP().toString() : String("");
  res["rssi"]     = sta ? WiFi.RSSI() : 0;
  res["sd"] = sdCardReady;
  serializeJson(res, out); out.println();
}

static void cmdBleScan(JsonDocument& req, Print& out) {
  int secs = req["secs"] | 10;
  if (secs < 1)  secs = 1;
  if (secs > 30) secs = 30;

  if (!NimBLEDevice::isInitialized()) NimBLEDevice::init("ESPectro");
  bleScanStart();
  uint32_t t0 = millis();
  while (millis() - t0 < (uint32_t)secs * 1000) delay(50);
  bleScanStop();

  static BleDevInfo list[BLE_SCAN_MAX];   // static: fuera de la pila
  int n = bleScanCopyList(list, BLE_SCAN_MAX);

  JsonDocument res;
  res["ok"] = true; res["cmd"] = "ble_scan"; res["secs"] = secs; res["count"] = n;
  JsonArray arr = res["devices"].to<JsonArray>();
  for (int i = 0; i < n; i++) {
    JsonObject o = arr.add<JsonObject>();
    o["mac"]  = list[i].mac;
    o["name"] = list[i].name;
    o["tag"]  = list[i].tag;
    o["rssi"] = list[i].rssi;
    char comp[8];
    if (list[i].company) snprintf(comp, sizeof(comp), "0x%04X", list[i].company);
    else comp[0] = '\0';
    o["company"]  = comp;
    o["services"] = list[i].svcs;
  }
  serializeJson(res, out); out.println();
}

static void cmdWifiStart(Print& out) {
  char ip[20] = {0};
  bool ok = mcpWifiStart(ip, sizeof(ip));
  JsonDocument res;
  res["ok"] = ok; res["cmd"] = "wifi_start";
  if (ok) { res["ip"] = ip; res["port"] = MCP_WIFI_PORT; }
  else    { res["error"] = "wifi_no_conecta"; }
  serializeJson(res, out); out.println();
}

static void cmdWifiStop(Print& out) {
  mcpWifiStop();
  JsonDocument res; res["ok"] = true; res["cmd"] = "wifi_stop";
  serializeJson(res, out); out.println();
}

static void sendError(Print& out, const char* msg, const char* cmd = "") {
  JsonDocument res; res["ok"] = false; res["cmd"] = cmd; res["error"] = msg;
  serializeJson(res, out); out.println();
}

/* --- wifi_scan: redes WiFi 2.4GHz cercanas --- */
static const char* authStr(int a){
  switch(a){
    case WIFI_AUTH_OPEN:            return "OPEN";
    case WIFI_AUTH_WEP:             return "WEP";
    case WIFI_AUTH_WPA_PSK:         return "WPA";
    case WIFI_AUTH_WPA2_PSK:        return "WPA2";
    case WIFI_AUTH_WPA_WPA2_PSK:    return "WPA/2";
    case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2-EAP";
    case WIFI_AUTH_WPA3_PSK:        return "WPA3";
    case WIFI_AUTH_WPA2_WPA3_PSK:   return "WPA2/3";
    default:                        return "?";
  }
}

static void cmdWifiScan(Print& out){
  bool apActive = (WiFi.getMode() & WIFI_MODE_AP) != 0;   // ¿Companion AP levantado?
  WiFi.mode(apActive ? WIFI_AP_STA : WIFI_STA);           // conserva el AP si está activo
  if(!apActive) WiFi.disconnect();
  int n = WiFi.scanNetworks();          // bloqueante ~2-4 s
  JsonDocument res;
  res["ok"]=true; res["cmd"]="wifi_scan"; res["count"]=(n<0?0:n);
  JsonArray arr = res["networks"].to<JsonArray>();
  for(int i=0;i<n;i++){
    JsonObject o=arr.add<JsonObject>();
    o["ssid"]  = WiFi.SSID(i);
    o["bssid"] = WiFi.BSSIDstr(i);
    o["rssi"]  = WiFi.RSSI(i);
    o["ch"]    = WiFi.channel(i);
    o["enc"]   = authStr(WiFi.encryptionType(i));
  }
  serializeJson(res,out); out.println();
  WiFi.scanDelete();
  if(apActive) WiFi.mode(WIFI_AP);   // suelta el STA, deja solo el AP
  else         WiFi.mode(WIFI_OFF);  // comportamiento original (USB)
}

/* --- ble_track: sigue el RSSI de una MAC (Fox Hunt por IA) --- */
static void cmdBleTrack(JsonDocument& req, Print& out){
  const char* mac = req["mac"] | "";
  if(!mac[0]){ sendError(out,"falta_mac","ble_track"); return; }
  int secs = req["secs"] | 8;
  if(secs<1) secs=1;  if(secs>30) secs=30;

  if(!NimBLEDevice::isInitialized()) NimBLEDevice::init("ESPectro");
  bleScanStart();

  JsonDocument res;
  res["ok"]=true; res["cmd"]="ble_track"; res["mac"]=mac; res["secs"]=secs;
  JsonArray arr = res["samples"].to<JsonArray>();
  int last=-127; bool seen=false;
  uint32_t t0=millis();
  while(millis()-t0 < (uint32_t)secs*1000){
    delay(300);
    int r = bleScanRssiOf(mac);
    arr.add(r);
    if(r > -127){ last=r; seen=true; }
  }
  bleScanStop();
  res["last"]=last; res["seen"]=seen;
  serializeJson(res,out); out.println();
}

/* ---------------------------- despachador -------------------------------- */
void mcpHandleLine(const char* line, Print& out) {
  if (line[0] != '{') return;                 // ignora lo que no es JSON
  JsonDocument req;
  if (deserializeJson(req, line)) { sendError(out, "json_invalido"); return; }

  const char* cmd = req["cmd"] | "";
  if      (!strcmp(cmd, "ping"))       cmdPing(out);
  else if (!strcmp(cmd, "ble_scan"))   cmdBleScan(req, out);
  else if (!strcmp(cmd, "wifi_scan")) cmdWifiScan(out);
  else if (!strcmp(cmd, "ble_track")) cmdBleTrack(req, out);
  else if (!strcmp(cmd, "wifi_start")) cmdWifiStart(out);
  else if (!strcmp(cmd, "wifi_stop"))  cmdWifiStop(out);
  else if (!strcmp(cmd, "ir_list"))    mcpIrList(req["dir"] | "", req["file"] | "", out);
  else if (!strcmp(cmd, "ir_send"))    mcpIrSend(req["dir"] | "", req["file"] | "", req["name"] | "", req["index"] | -1, out);
    else if (!strcmp(cmd, "ir_read"))    { uint32_t s = req["seconds"] | 8; mcpIrRead(s * 1000UL, out); }
  else if (!strcmp(cmd, "ir_tvbgone")) mcpIrTvBGone(out);
  else if (!strcmp(cmd, "ir_delete"))  mcpIrDelete(req["dir"] | "", req["file"] | "", out);
  else if (!strcmp(cmd, "ir_rename")) mcpIrRename(req["dir"] | "", req["file"] | "", req["name"] | "", out);
  else if (!strcmp(cmd, "ir_rename_signal")) mcpIrRenameSignal(req["dir"] | "", req["file"] | "", req["index"] | -1, req["name"] | "", out);
  else if (!strcmp(cmd, "ir_capture")) { uint32_t s = req["seconds"] | 8; mcpIrCapture(req["file"] | "", req["name"] | "", s * 1000UL, out); }
  else if (!strcmp(cmd, "status"))     cmdStatus(out);
  else                                 sendError(out, "cmd_desconocido", cmd);
}

/* -------------------------------- USB ------------------------------------ */
void mcpApiBegin() {
  JsonDocument res;
  res["ok"] = true; res["event"] = "boot";
  res["device"] = "ESPectro"; res["fw"] = FW_VERSION;
  serializeJson(res, Serial); Serial.println();
}

void mcpApiTick() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (lineLen > 0) { lineBuf[lineLen] = '\0'; mcpHandleLine(lineBuf, Serial); lineLen = 0; }
    } else if (lineLen < sizeof(lineBuf) - 1) {
      lineBuf[lineLen++] = c;
    } else {
      lineLen = 0;
    }
  }
}
