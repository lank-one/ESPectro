# Hunt — Reconocimiento BLE y detección de rastreadores

> **⚠️ Solo escucha.** Las herramientas de Hunt son **100% pasivas**: solo *reciben* anuncios BLE. ESPectro nunca transmite mientras escanea o rastrea. Las etiquetas de detección son **pistas, no pruebas** — los anuncios BLE no están autenticados, así que cualquier dispositivo puede imitar a otro. Úsalo para barridos defensivos (p. ej. comprobar si un rastreador desconocido te sigue) y aprendizaje, no para vigilar a terceros.

Hunt es una sección del menú principal (icono de zorro) que convierte ESPectro en una herramienta pasiva de reconocimiento Bluetooth Low Energy. Tiene dos modos sobre un mismo motor de escaneo: un **escáner BLE** y un **Fox Hunt** (rastreo físico por RSSI del dispositivo elegido).

## Índice
- [Escáner BLE](#escáner-ble)
- [Fox Hunt](#fox-hunt)
- [Clasificación de rastreadores](#clasificación-de-rastreadores)
- [Limitaciones y ética](#limitaciones-y-ética)
- [Archivos fuente](#archivos-fuente)

## Escáner BLE

Escanea de forma continua los dispositivos BLE cercanos y los lista, ordenados por intensidad de señal (RSSI). De cada uno muestra:

| Campo | Significado |
|---|---|
| Tag | Clasificación automática del tipo de dispositivo/rastreador (ver tabla abajo), o vacío si es desconocido |
| Nombre | Nombre anunciado, si lo hay |
| MAC | Dirección Bluetooth |
| RSSI | Intensidad de señal en dBm (más cerca de 0 = más cerca físicamente) |

Mantiene hasta 40 dispositivos en memoria (descarte LRU al llenarse). El escáner también lee el **company ID del fabricante** y los **service UUIDs** anunciados de cada dispositivo, que ayudan a identificar por fabricante un dispositivo sin nombre.

## Fox Hunt

Elige un dispositivo de la lista del escáner (OK) y ESPectro pasa a una pantalla de rastreo para ayudarte a **localizarlo físicamente**:

- Un **RSSI** grande y suavizado.
- Una **barra de proximidad** (−90…−40 dBm mapeado a 0…100 %).
- Una tendencia **CALIENTE / FRÍO** según te mueves — te acercas o te alejas respecto a una referencia lenta.
- **"BUSCANDO"** cuando se deja de ver el objetivo.

Back vuelve a la lista. Es la técnica clásica de "caza del zorro" (radiogoniometría) aplicada a BLE.

## Clasificación de rastreadores

El escáner etiqueta familias conocidas de rastreadores de objetos y dispositivos a partir de sus datos de anuncio. Los identificadores se contrastaron con [la lista de rastreadores Bluetooth de Kismet](https://www.kismetwireless.net/docs/readme/datasources/bluetooth-trackers/) y [magikh0e/surveillance-signatures](https://github.com/magikh0e/surveillance-signatures).

| Tag | Familia | Detectado por |
|---|---|---|
| `FindMy` | Apple AirTag / accesorio Find My (separado) | Manufacturer data `0x004C`, byte de tipo `0x12` |
| `Apple` | Otro dispositivo Apple | Manufacturer data `0x004C` |
| `Flipper` | Flipper Zero | Service UUID `0x3081`–`0x3083`, o nombre |
| `Tile` | Rastreador Tile | Service UUID/data `0xFEED` / `0xFEEC` |
| `SmartTag` | Samsung Galaxy SmartTag | Service `0xFD5A` |
| `GoogleFMD` | Etiqueta de la red Google Find My Device | Service data `0xFEAA`, byte de frame `0x40`/`0x41` |
| `Chipolo` | Rastreador Chipolo | Service data `0xFE33` |
| `Pebblebee` | Rastreador Pebblebee | Service UUID `0xFA25` |
| `DULT` | Rastreador anti-stalking genérico (estándar cross-industry) | Service data `0xFCB2` |
| `Flock` | Cámara ALPR de Flock Safety | Coincidencia de OUI de la MAC |

> **⚠️ Son heurísticas.** Los anuncios BLE no están autenticados y algunos fabricantes reutilizan identificadores no oficiales, así que una etiqueta puede fallar en ambos sentidos (falso positivo o no detección). Se *excluyeron* a propósito para evitar falsos positivos: el company ID genérico de Samsung (`0x0075`, que emiten todos los móviles Samsung) y el `0xFEAA` sin el byte de frame de Google (eso solo es una baliza Eddystone).

## Limitaciones y ética

- **Solo pasivo** — ESPectro no transmite durante Hunt. Las funciones disruptivas/de jamming del firmware siguen **desactivadas** por diseño (ver el aviso legal del README principal).
- **MACs de privacidad** — los rastreadores y móviles modernos rotan direcciones aleatorias, lo que limita el rastreo persistente solo por MAC.
- Usos previstos: autocomprobaciones anti-stalking, aprender BLE e investigación de seguridad autorizada. No lo uses para rastrear a personas sin su consentimiento.

## Archivos fuente

- `firmware/src/ble_scan.cpp` / `ble_scan.h` — motor de escaneo, almacén de dispositivos y el clasificador `classifyDevice()`.
- `firmware/src/main.cpp` — sección Hunt del menú y la UI `handleHuntSubmenu()` / rastreo.
