#pragma once
/* ============================================================================
   ESPectro — PC Link por WiFi (STA) para el servidor MCP
   ----------------------------------------------------------------------------
   El ESPectro se une a tu WiFi y levanta un servidor TCP que habla el MISMO
   protocolo JSON-líneas que el USB. El cliente debe autenticarse primero:
       {"cmd":"auth","token":"<MCP_WIFI_TOKEN>"}
   Después, cualquier comando (ping, ble_scan, ...).
   ============================================================================ */

#include <Arduino.h>

/* ===================== CONFIG — EDITA ESTO antes de compilar ============== */
#define MCP_WIFI_SSID   "TU_SSID"              // tu red WiFi (2.4 GHz)
#define MCP_WIFI_PASS   "TU_PASSWORD"
#define MCP_WIFI_TOKEN  "cambia-este-token"    // clave del PC Link (auth)
#define MCP_WIFI_PORT   8686
#define MCP_WIFI_AUTOSTART 0   // 1 = arranca el PC Link solo al encender (powerbank/campo); 0 = manual (wifi_start)
/* ========================================================================= */

// Llamar en setup(): si MCP_WIFI_AUTOSTART=1, arranca el PC Link al encender.
void mcpWifiBegin();

// Conecta WiFi (STA) y arranca el servidor TCP. Devuelve true si conectó.
// Copia la IP obtenida en ipOut (buffer >= 16 bytes).
bool mcpWifiStart(char* ipOut, size_t ipLen);

// Para el servidor y desconecta WiFi.
void mcpWifiStop();

// Procesa cliente/comandos del PC Link. Llamar en loop().
void mcpWifiTick();

// ¿Está activo el PC Link WiFi?
bool mcpWifiActive();
