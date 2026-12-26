#pragma once
/* ============================================================================
   ESPectro — BLE Scanner / motor de caza (NimBLE 2.x)
   Lista acotada de dispositivos BLE (MAC + RSSI + nombre + etiqueta de tipo),
   con clasificador (Flipper/Apple-FindMy/Flock) y selección de objetivo.
   NO inicializa NimBLE: lo gestiona quien lo llama.
   ============================================================================ */

#include <Arduino.h>

#define BLE_SCAN_MAX 40   // máximo de dispositivos en memoria (LRU al llenarse)

// Arranca el escaneo continuo (asume NimBLE ya inicializado). Resetea lista/selección.
void bleScanStart();

// Para el escaneo (no desinicializa NimBLE).
void bleScanStop();

// Procesa un ciclo: botones (Up/Down scroll, OK elige objetivo, Back salir) + redibujo.
// Devuelve false cuando se pulsa BACK.
bool bleScanTick();

// Si se eligió objetivo con OK, copia su MAC (18 bytes) a 'out' y devuelve true (una vez).
bool bleScanConsumeSelection(char* out);

// RSSI actual de una MAC concreta (para Fox Hunt). Devuelve -127 si no se ve ahora.
int bleScanRssiOf(const char* mac);

// --- API para el servidor MCP ---
// Vuelca la lista actual de dispositivos (ordenada por RSSI desc) a 'out'.
// Devuelve cuántos copió (<= maxOut).
struct BleDevInfo {
  char     mac[18];
  char     name[20];
  char     tag[12];    // FindMy/Apple/Flipper/Flock/Tile/SmartTag/GoogleFMD/Chipolo/Pebblebee/DULT o ""
  uint16_t company;    // company ID del manufacturer data (0 = ninguno)
  char     svcs[48];   // service UUIDs anunciados, hex separados por coma
  int      rssi;
};
int bleScanCopyList(BleDevInfo* out, int maxOut);
