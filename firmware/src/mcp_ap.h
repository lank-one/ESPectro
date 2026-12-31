#pragma once
/* ============================================================================
   ESPectro — Companion AP (SoftAP + servidor web) para control desde el movil
   ----------------------------------------------------------------------------
   El ESPectro crea SU PROPIA red WiFi (SoftAP). Conectas el movil a esa red y
   abres http://192.168.4.1 en el navegador: una pagina servida por el propio
   dispositivo manda comandos al MISMO despachador JSON (mcpHandleLine) que usan
   el USB y el PC Link por WiFi (STA). No hace falta instalar ninguna app.

   Fase 1 del "ESPectro Companion" (control de campo sin portatil).
   Arranque MANUAL desde el menu: Settings -> Companion.
   ============================================================================ */

#include <Arduino.h>

/* ===================== CONFIG — EDITA ESTO antes de compilar ============== */
#define MCP_AP_SSID   "ESPectro"          // nombre de la red que crea el equipo
#define MCP_AP_PASS   "espectro-field"    // clave WPA2 (minimo 8 caracteres)
#define MCP_AP_PORT   80                  // puerto del servidor web
// --- OTA pull (Fase B): URL del .bin del ultimo Release de GitHub ---------
#define OTA_URL "https://github.com/lank-one/ESPectro/releases/latest/download/firmware.bin"
/* ========================================================================= */

// Arranca el SoftAP + servidor web. Devuelve true si el AP se levanto.
bool mcpApStart();

// Para el servidor web y apaga el SoftAP.
void mcpApStop();

// ¿Esta activo el Companion AP?
bool mcpApActive();

// Atiende las peticiones web. Llamar en loop() (no hace nada si esta inactivo).
void mcpApTick();

// Datos para mostrar en pantalla.
const char* mcpApSsid();   // SSID del AP
const char* mcpApPass();   // clave del AP
const char* mcpApIp();     // IP del portal (normalmente 192.168.4.1)

// Credenciales WiFi STA guardadas (Fase A OTA pull). Vacio si no hay red.
const char* mcpStaSsid();
const char* mcpStaPass();

// Ultimo comando recibido por el Companion (para feedback en la OLED).
const char* mcpApLastCmd();
uint32_t    mcpApLastCmdAt();
int         mcpApClients();   // nº de dispositivos conectados al AP
