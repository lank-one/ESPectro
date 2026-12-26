/* ============================================================================
   ESPectro — PC Link por WiFi (STA) + servidor TCP con auth por token.
   Reutiliza el despachador compartido (mcpHandleLine) de mcp_api.
   ============================================================================ */

#include "mcp_wifi.h"
#include "mcp_api.h"       // mcpHandleLine
#include <WiFi.h>
#include <ArduinoJson.h>

static WiFiServer gServer(MCP_WIFI_PORT);
static WiFiClient gClient;
static bool   gActive = false;
static bool   gAuthed = false;
static char   gBuf[512];
static size_t gLen = 0;

void mcpWifiBegin() {
#if MCP_WIFI_AUTOSTART
  char ip[20];
  mcpWifiStart(ip, sizeof(ip));   // intenta conectar al arrancar (hasta 15 s)
#endif
}

bool mcpWifiStart(char* ipOut, size_t ipLen) {
  if (ipOut && ipLen) ipOut[0] = '\0';
  WiFi.mode(WIFI_STA);
  WiFi.begin(MCP_WIFI_SSID, MCP_WIFI_PASS);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(200);
  if (WiFi.status() != WL_CONNECTED) return false;

  gServer.begin();
  gServer.setNoDelay(true);
  gActive = true; gAuthed = false; gLen = 0;
  if (ipOut) { strncpy(ipOut, WiFi.localIP().toString().c_str(), ipLen - 1); ipOut[ipLen - 1] = '\0'; }
  return true;
}

void mcpWifiStop() {
  if (gClient) gClient.stop();
  gServer.end();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  gActive = false; gAuthed = false; gLen = 0;
}

bool mcpWifiActive() { return gActive; }

static void handleWifiLine(const char* line) {
  if (line[0] != '{') return;

  if (!gAuthed) {                              // exige auth antes de nada
    JsonDocument req;
    if (deserializeJson(req, line)) return;
    const char* cmd = req["cmd"] | "";
    if (!strcmp(cmd, "auth")) {
      const char* tok = req["token"] | "";
      if (!strcmp(tok, MCP_WIFI_TOKEN)) {
        gAuthed = true;
        gClient.println("{\"ok\":true,\"cmd\":\"auth\"}");
      } else {
        gClient.println("{\"ok\":false,\"cmd\":\"auth\",\"error\":\"token_invalido\"}");
        gClient.stop();
      }
    } else {
      gClient.println("{\"ok\":false,\"error\":\"auth_requerida\"}");
    }
    return;
  }

  mcpHandleLine(line, gClient);                // autenticado -> mismo despachador que USB
}

void mcpWifiTick() {
  if (!gActive) return;

  if (!gClient || !gClient.connected()) {      // acepta un cliente nuevo
    WiFiClient nc = gServer.available();
    if (nc) { gClient = nc; gAuthed = false; gLen = 0; }
  }

  if (gClient && gClient.connected()) {
    while (gClient.available()) {
      char c = gClient.read();
      if (c == '\n' || c == '\r') {
        if (gLen > 0) { gBuf[gLen] = '\0'; handleWifiLine(gBuf); gLen = 0; }
      } else if (gLen < sizeof(gBuf) - 1) {
        gBuf[gLen++] = c;
      } else {
        gLen = 0;
      }
    }
  }
}
