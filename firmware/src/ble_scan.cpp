/* ============================================================================
   ESPectro — BLE Scanner / motor de caza
   Pasos 1-3 (motor + clasificador Flipper/Apple/Flock) + Incremento 2 (selección).
   NimBLE-Arduino 2.x.
   ============================================================================ */

#include "ble_scan.h"
#include "display.h"
#include "CONFIG.h"
#include <GyverButton.h>
#include <NimBLEDevice.h>
#include <string>
#include <strings.h>   // strncasecmp

// --- objetos globales del firmware (definidos en main.cpp) ---
extern DisplayType display;
extern GButton buttonUp;
extern GButton buttonDown;
extern GButton buttonOK;
extern GButton buttonBack;

/* ----------------------------- Almacén acotado --------------------------- */
struct BleDev {
  char     mac[18];   // "AA:BB:CC:DD:EE:FF"
  char     name[20];
  char     tag[12];   // FindMy/Apple/Flipper/Flock/Tile/SmartTag/GoogleFMD/Chipolo/Pebblebee/DULT o ""
  uint16_t company;   // company ID del manufacturer data (0 = ninguno)
  char     svcs[48];  // service UUIDs anunciados, hex separados por coma (ej "0xfeed")
  int      rssi;
  uint32_t lastSeen;
};

static BleDev            gList[BLE_SCAN_MAX];
static volatile int      gCount = 0;
static SemaphoreHandle_t gMutex = nullptr;

/* --------------------------- Helpers de anuncio -------------------------- */
// ¿Alguno de los service UUID ANUNCIADOS es el de 16 bits 'v'?
static bool svcUuidIs(const NimBLEAdvertisedDevice* d, uint16_t v) {
  for (int i = 0; i < d->getServiceUUIDCount(); i++)
    if (d->getServiceUUID(i) == NimBLEUUID(v)) return true;
  return false;
}
// Devuelve los bytes del SERVICE DATA del UUID 16 bits 'v' (true si existe).
static bool svcDataGet(const NimBLEAdvertisedDevice* d, uint16_t v, std::string& out) {
  for (int i = 0; i < d->getServiceDataCount(); i++)
    if (d->getServiceDataUUID(i) == NimBLEUUID(v)) { out = d->getServiceData(i); return true; }
  return false;
}
static bool svcDataHas(const NimBLEAdvertisedDevice* d, uint16_t v) {
  std::string tmp; return svcDataGet(d, v, tmp);
}

/* --------------------------- Clasificador -------------------------------- */
// Fuentes de los identificadores: Kismet (bluetooth-trackers) + magikh0e/
// surveillance-signatures. NOTA: anuncios NO autenticados -> son PISTAS, no
// pruebas; un dispositivo puede falsear su tipo. Orden: marca concreta antes
// que el comodín DULT.
static void classifyDevice(const NimBLEAdvertisedDevice* d, char* out, size_t n) {
  out[0] = '\0';
  #define TAG(s) do { strncpy(out, (s), n - 1); out[n - 1] = '\0'; return; } while (0)

  // --- Flipper Zero: service UUID 0x3081/0x3082/0x3083 o nombre ---
  if (svcUuidIs(d, 0x3081) || svcUuidIs(d, 0x3082) || svcUuidIs(d, 0x3083)) TAG("Flipper");
  if (d->haveName()) {
    std::string nm = d->getName();
    if (nm.size() >= 7 && strncasecmp(nm.c_str(), "flipper", 7) == 0) TAG("Flipper");
  }

  // --- Apple (manufacturer data 0x004C; tipo 0x12 = Find My separado) ---
  if (d->haveManufacturerData()) {
    std::string md = d->getManufacturerData(0);
    if (md.size() >= 3 && (uint8_t)md[0] == 0x4C && (uint8_t)md[1] == 0x00)
      TAG((uint8_t)md[2] == 0x12 ? "FindMy" : "Apple");
  }

  // --- Rastreadores de objetos (anti-stalking) ---
  if (svcUuidIs(d, 0xFEED) || svcUuidIs(d, 0xFEEC) ||
      svcDataHas(d, 0xFEED) || svcDataHas(d, 0xFEEC)) TAG("Tile");
  if (svcUuidIs(d, 0xFD5A) || svcDataHas(d, 0xFD5A))  TAG("SmartTag");   // Samsung
  { // Google Find My Device: service data 0xFEAA con primer byte 0x40/0x41
    std::string sd;                                                      // (0xFEAA a secas = Eddystone)
    if (svcDataGet(d, 0xFEAA, sd) && sd.size() >= 1 &&
        ((uint8_t)sd[0] == 0x40 || (uint8_t)sd[0] == 0x41)) TAG("GoogleFMD");
  }
  if (svcDataHas(d, 0xFE33)) TAG("Chipolo");
  if (svcUuidIs(d, 0xFA25))  TAG("Pebblebee");
  if (svcDataHas(d, 0xFCB2)) TAG("DULT");    // estándar genérico anti-stalking

  // --- Flock Safety / Penguin: por OUI de la MAC (3 primeros bytes) ---
  {
    static const char* FLOCK_OUI[] = {
      "58:8e:81","cc:cc:cc","ec:1b:bd","90:35:ea","04:0d:84","f0:82:c0",
      "1c:34:f1","38:5b:44","94:34:69","b4:e3:f9","70:c9:4e","3c:91:80",
      "d8:f3:bc","80:30:49","14:5a:fc","74:4c:a1","08:3a:88","9c:2f:9d",
      "cc:09:24","ed:c7:63","e8:ce:56","ea:0c:ea","d8:8f:14","f9:d9:c0",
      "f1:32:f9","f6:a0:76","e4:1c:9e","e7:f2:43","e2:71:33","da:91:a9",
      "e1:0e:15","c8:ae:87","f4:ed:b2","d8:bf:b5","ee:8f:3c","d7:2b:21","ea:5a:98"
    };
    const int FLOCK_N = sizeof(FLOCK_OUI) / sizeof(FLOCK_OUI[0]);
    std::string a = d->getAddress().toString();
    for (int i = 0; i < FLOCK_N; i++) {
      if (a.size() >= 8 && strncasecmp(a.c_str(), FLOCK_OUI[i], 8) == 0) {
        TAG("Flock");
      }
    }
  }
  #undef TAG
}

// Inserta o actualiza un dispositivo (llamado desde la tarea de NimBLE).
static void upsertDevice(const char* mac, const char* name, const char* tag, int rssi,
                         uint16_t company, const char* svcs) {
  if (!gMutex) return;
  if (xSemaphoreTake(gMutex, pdMS_TO_TICKS(10)) != pdTRUE) return;

  for (int i = 0; i < gCount; i++) {
    if (strncmp(gList[i].mac, mac, sizeof(gList[i].mac)) == 0) {
      gList[i].rssi = rssi;
      gList[i].lastSeen = millis();
      if (name[0] && !gList[i].name[0]) strncpy(gList[i].name, name, sizeof(gList[i].name) - 1);
      if (tag[0]  && !gList[i].tag[0])  strncpy(gList[i].tag,  tag,  sizeof(gList[i].tag)  - 1);
      if (company && !gList[i].company) gList[i].company = company;
      if (svcs[0] && !gList[i].svcs[0]) strncpy(gList[i].svcs, svcs, sizeof(gList[i].svcs) - 1);
      xSemaphoreGive(gMutex);
      return;
    }
  }

  int slot;
  if (gCount < BLE_SCAN_MAX) {
    slot = gCount++;
  } else {
    slot = 0;
    for (int i = 1; i < gCount; i++)
      if (gList[i].lastSeen < gList[slot].lastSeen) slot = i;
  }
  memset(&gList[slot], 0, sizeof(BleDev));
  strncpy(gList[slot].mac,  mac,  sizeof(gList[slot].mac)  - 1);
  strncpy(gList[slot].name, name, sizeof(gList[slot].name) - 1);
  strncpy(gList[slot].tag,  tag,  sizeof(gList[slot].tag)  - 1);
  strncpy(gList[slot].svcs, svcs, sizeof(gList[slot].svcs) - 1);
  gList[slot].company  = company;
  gList[slot].rssi     = rssi;
  gList[slot].lastSeen = millis();

  xSemaphoreGive(gMutex);
}

/* ------------------------------ Callback NimBLE -------------------------- */
class ScanCB : public NimBLEScanCallbacks {
  void onResult(const NimBLEAdvertisedDevice* d) override {
    char mac[18]; char name[20] = {0}; char tag[12] = {0};
    std::string a = d->getAddress().toString();
    strncpy(mac, a.c_str(), sizeof(mac) - 1); mac[sizeof(mac) - 1] = '\0';
    if (d->haveName()) {
      std::string nm = d->getName();
      strncpy(name, nm.c_str(), sizeof(name) - 1);
    }
    classifyDevice(d, tag, sizeof(tag));

    // company ID (primeros 2 bytes del manufacturer data, little-endian)
    uint16_t company = 0;
    if (d->haveManufacturerData()) {
      std::string md = d->getManufacturerData(0);
      if (md.size() >= 2) company = (uint8_t)md[0] | ((uint8_t)md[1] << 8);
    }
    // service UUIDs anunciados -> "0xfeed,0xfd5a" (hex, coma-separado)
    char svcs[48] = {0}; size_t sl = 0;
    for (int i = 0; i < d->getServiceUUIDCount() && sl < sizeof(svcs) - 12; i++) {
      std::string us = d->getServiceUUID(i).toString();
      if (sl) svcs[sl++] = ',';
      for (size_t k = 0; k < us.size() && sl < sizeof(svcs) - 1; k++) svcs[sl++] = us[k];
    }
    svcs[sl] = '\0';

    upsertDevice(mac, name, tag, d->getRSSI(), company, svcs);
  }
};
static ScanCB gScanCB;

/* ------------------------------ Vista + selección ----------------------- */
static int           gSel = 0;
static int           gTop = 0;
static uint32_t      gLastDraw = 0;
static const uint8_t ROWS = 6;

static char          gCurMac[18] = {0};       // MAC resaltada ahora mismo
static char          gSelectedMac[18] = {0};  // MAC elegida con OK
static bool          gHasSelection = false;

static int snapshotSorted(BleDev* out, int maxOut) {
  if (!gMutex) return 0;
  int n = 0;
  if (xSemaphoreTake(gMutex, pdMS_TO_TICKS(20)) != pdTRUE) return 0;
  n = gCount < maxOut ? gCount : maxOut;
  for (int i = 0; i < n; i++) out[i] = gList[i];
  xSemaphoreGive(gMutex);
  for (int i = 1; i < n; i++) {        // orden por RSSI desc (n<=40)
    BleDev k = out[i]; int j = i - 1;
    while (j >= 0 && out[j].rssi < k.rssi) { out[j + 1] = out[j]; j--; }
    out[j + 1] = k;
  }
  return n;
}

static void drawList() {
  static BleDev snap[BLE_SCAN_MAX];   // static: fuera de la pila (evita stack overflow)
  int n = snapshotSorted(snap, BLE_SCAN_MAX);

  if (gSel >= n) gSel = n > 0 ? n - 1 : 0;
  if (gSel < 0)  gSel = 0;
  if (gSel < gTop) gTop = gSel;
  if (gSel >= gTop + ROWS) gTop = gSel - ROWS + 1;
  if (gTop < 0) gTop = 0;

  // recuerda la MAC resaltada (para seleccionar con OK)
  if (n > 0) { strncpy(gCurMac, snap[gSel].mac, sizeof(gCurMac) - 1); gCurMac[sizeof(gCurMac) - 1] = '\0'; }
  else gCurMac[0] = '\0';

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(0, 0);
  display.print(F("BLE Scan  ["));
  display.print(n);
  display.println(F("]"));

  if (n == 0) {
    display.setCursor(0, 16);
    display.println(F("Escaneando..."));
  } else {
    for (int r = 0; r < ROWS; r++) {
      int idx = gTop + r;
      if (idx >= n) break;
      int y = 10 + r * 9;
      display.setCursor(0, y);
      display.print(idx == gSel ? F(">") : F(" "));
      if (snap[idx].tag[0]) {
        display.print(snap[idx].tag); display.print(' '); display.print(snap[idx].mac + 12);
      } else if (snap[idx].name[0]) {
        display.print(snap[idx].name);
      } else {
        display.print(snap[idx].mac);
      }
      display.setCursor(98, y);
      display.print(snap[idx].rssi);
    }
  }
  display.display();
}

/* --------------------------------- API ---------------------------------- */
void bleScanStart() {
  if (!gMutex) gMutex = xSemaphoreCreateMutex();
  if (xSemaphoreTake(gMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
    gCount = 0;
    xSemaphoreGive(gMutex);
  }
  gSel = 0; gTop = 0; gLastDraw = 0;
  gCurMac[0] = '\0'; gSelectedMac[0] = '\0'; gHasSelection = false;

  NimBLEScan* s = NimBLEDevice::getScan();
  s->setScanCallbacks(&gScanCB, false);
  s->setActiveScan(true);
  s->setInterval(100);
  s->setWindow(99);
  s->setMaxResults(0);
  s->start(0, false);
  drawList();
}

void bleScanStop() {
  NimBLEScan* s = NimBLEDevice::getScan();
  if (s) { s->stop(); s->clearResults(); }
}

bool bleScanTick() {
  if (buttonBack.isClick()) return false;

  bool moved = false;
  if (buttonDown.isClick()) { gSel++; moved = true; }
  if (buttonUp.isClick())   { gSel--; moved = true; }

  // OK = elegir el dispositivo resaltado como objetivo
  if (buttonOK.isClick() && gCurMac[0]) {
    strncpy(gSelectedMac, gCurMac, sizeof(gSelectedMac) - 1);
    gSelectedMac[sizeof(gSelectedMac) - 1] = '\0';
    gHasSelection = true;
  }

  if (moved || millis() - gLastDraw > 300) {
    drawList();
    gLastDraw = millis();
  }
  return true;
}

// Si se eligió un objetivo con OK, copia su MAC a 'out' y devuelve true (una vez).
bool bleScanConsumeSelection(char* out) {
  if (!gHasSelection) return false;
  strncpy(out, gSelectedMac, 18 - 1);
  out[18 - 1] = '\0';
  gHasSelection = false;
  return true;
}

// RSSI actual del objetivo (para el Fox Hunt). -127 si no se ve ahora.
int bleScanRssiOf(const char* mac) {
  if (!gMutex || !mac || !mac[0]) return -127;
  int rssi = -127;
  if (xSemaphoreTake(gMutex, pdMS_TO_TICKS(20)) != pdTRUE) return -127;
  for (int i = 0; i < gCount; i++) {
    if (strncmp(gList[i].mac, mac, sizeof(gList[i].mac)) == 0) { rssi = gList[i].rssi; break; }
  }
  xSemaphoreGive(gMutex);
  return rssi;
}

/* --------------------------- API para el MCP ---------------------------- */
// Copia la lista actual (ordenada por RSSI desc) a un array público.
int bleScanCopyList(BleDevInfo* out, int maxOut) {
  static BleDev snap[BLE_SCAN_MAX];   // static: fuera de la pila (evita stack overflow)
  int n = snapshotSorted(snap, BLE_SCAN_MAX);
  if (n > maxOut) n = maxOut;
  for (int i = 0; i < n; i++) {
    strncpy(out[i].mac,  snap[i].mac,  sizeof(out[i].mac));  out[i].mac[sizeof(out[i].mac)-1]='\0';
    strncpy(out[i].name, snap[i].name, sizeof(out[i].name)); out[i].name[sizeof(out[i].name)-1]='\0';
    strncpy(out[i].tag,  snap[i].tag,  sizeof(out[i].tag));  out[i].tag[sizeof(out[i].tag)-1]='\0';
    strncpy(out[i].svcs, snap[i].svcs, sizeof(out[i].svcs)); out[i].svcs[sizeof(out[i].svcs)-1]='\0';
    out[i].company = snap[i].company;
    out[i].rssi    = snap[i].rssi;
  }
  return n;
}
