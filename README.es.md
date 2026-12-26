# ESPectro

<p align="center">
  <a href="README.md">🇬🇧 English</a> · <a href="README.es.md">🇪🇸 Español</a>
</p>

<p align="center">
  <img src="docs/branding/logo-banner.jpg" width="480" alt="Logo de ESPectro">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/status-WIP-orange" alt="Status: Work in Progress">
  <img src="https://img.shields.io/badge/platform-ESP32-blue" alt="Platform: ESP32">
  <img src="https://img.shields.io/badge/firmware-ESP--HACK-critical" alt="Firmware: ESP-HACK">
  <img src="https://img.shields.io/badge/version-v1.3-blue" alt="Firmware version: v1.3">
  <img src="https://img.shields.io/github/license/lank-one/ESPectro" alt="License">
  <img src="https://img.shields.io/badge/sponsor-%E2%9D%A4-ff69b4?logo=githubsponsors" alt="Sponsor">
</p>

🚧 **En construcción** — el hardware y la documentación todavía se están desarrollando.

Un dispositivo DIY multifunción de pentesting basado en el firmware [ESP-HACK](https://github.com/Teapot174/ESP-HACK).

> 💛 **Apoya ESPectro** — este proyecto (hardware, firmware y documentación) se financia a través de [GitHub Sponsors](https://github.com/sponsors/lank-one), no se vende como producto terminado (ver [Aviso legal](#aviso-legal) para el motivo). Los patrocinios financian tiradas de PCBs, componentes y el mantenimiento continuo de la documentación — [hazte sponsor →](https://github.com/sponsors/lank-one)

## Índice

- [Estado del proyecto](#estado-del-proyecto)
- [Lista de materiales](#lista-de-materiales)
- [Guía de cableado](#guía-de-cableado)
- [Problemas conocidos y decisiones de diseño](#problemas-conocidos-y-decisiones-de-diseño)
- [MCP — Control por lenguaje natural](#mcp--control-por-lenguaje-natural-local-first)
- [Instalación del firmware](#instalación-del-firmware)
- [Aviso legal](#aviso-legal)
- [Créditos](#créditos)

## Estado del proyecto

**ESPectro-0** (prototipo) — funcional, pendiente de carcasa:

- [x] Componentes seleccionados y pedidos (BOM)
- [x] Montado sobre la PCB de referencia de ESP-HACK (sin separar / plano)
- [x] Firmware compilado y flasheado (fork ESPectro, entorno SH1106)
- [x] Todos los módulos cableados y probados: OLED, Wi-Fi, BT, microSD, CC1101 (SubGHz), IR TX/RX
- [x] Cableado y pinouts documentados ([Notas de montaje](docs/ASSEMBLY-NOTES.es.md))
- [x] **Hunt — reconocimiento BLE pasivo:** escáner, Fox Hunt (rastreo por RSSI) y detección multimarca de rastreadores (AirTag, Tile, SmartTag, Google FMD, Chipolo, Pebblebee, DULT…)
- [ ] Carcasa / case 3D
- [ ] Fotos finales del dispositivo montado

**ESPectro-1** (primera unidad compacta, apilada) — placa principal funcionando:

- [x] Separada por el V-score: placa principal y back plate
- [x] Botones, módulo microSD probado, zócalo del CC1101 y ESP32 soldados directamente
- [x] Firmware flasheado; OLED, botones, microSD y SubGHz probados en vivo
- [x] Cables de batería (BAT) soldados y comprobados
- [ ] OLED soldada (tras aislar con kapton)
- [ ] Emisor / receptor IR (componentes sueltos)
- [ ] Back plate: regulador AP2112K, interruptor, cargador TP4056, conector de batería
- [ ] Apilado con separadores + batería LiPo
- [ ] Carcasa compacta (OpenSCAD paramétrico)

**ESPectro-2 / 3 / 4** — pendientes (una de las placas espera a que se sustituya un módulo microSD defectuoso).

## Lista de materiales

Componentes para **una** unidad compacta de **ESPectro** con batería (de ESPectro-1 en adelante), con enlace de compra.
_(Precios aproximados, IVA incluido; envío y herramientas de soldadura no incluidos. "—" = precio pendiente de añadir.)_

### Placa principal

| Uds | Componente | Compra | Precio aprox. unidad |
| --- | --- | --- | --- |
| 1 | PCB a medida — diseño de referencia oficial de ESP-HACK | [JLCPCB](https://jlcpcb.com/) | 4,31 € |
| 1 | ESP32 Dev Kit, **38 pines, ancho (~28 mm)**, WROOM-32, USB-C, CP2102 — Diymore, 1 de un pack de 3 (10,99 € suelta) | [Amazon.es](https://www.amazon.es/dp/B0D9BSKR16) | ≈6,66 € |
| 1 | Módulo RF CC1101 433 MHz — ICQUANZX | [Amazon.es](https://www.amazon.es/dp/B07YX92NMP) | 8,99 € |
| 1 | Pantalla OLED 1.3" (SH1106, I²C) — ½ de un pack de 2 | [Amazon.es](https://www.amazon.es/dp/B0DFCKSWH9) | ≈6,00 € |
| 4 | Botones táctiles 6×6 mm, **2 pines SMD** — 4 de un pack de 20 | [AliExpress](https://es.aliexpress.com/item/4000678658427.html) | ≈0,44 € |
| 1 | Módulo microSD **3.3V** (mini, pinout `3V3·CS·MOSI·CLK·MISO·GND`) — Create idea, 1 de un pack de 10 | [Amazon.es](https://www.amazon.es/dp/B0DRXBF5RW) | ≈1,40 € |
| 1 + 1 | Receptor IR **VS1838B** + LED IR **940 nm 5 mm** (componentes sueltos) — 1 pareja de un kit EMSea 20+20 | [Amazon.es](https://www.amazon.es/dp/B0CN8KPVQM) | ≈0,64 € |
| 1 | Resistencia 100–220 Ω, ¼ W (en serie con el LED IR) — de un surtido (11,99 € el kit) | [Amazon.es](https://www.amazon.es/dp/B09LRWR4D2) | unos céntimos |
| 2 × 4 pines | Tira de pines **hembra** 2,54 mm (zócalo del CC1101) | [Amazon.es](https://www.amazon.es/ANGEEK-Single-Breakable-Connector-Arduino/dp/B07XXXNH9V) | ≈0,48 € |

### Back plate (alimentación)

| Uds | Componente | Compra | Precio aprox. unidad |
| --- | --- | --- | --- |
| 1 | Módulo cargador TP4056, USB-C, **con protección** (pads OUT± / B±) — StarMaker, 1 de un pack de 5 | [Amazon.es](https://www.amazon.es/dp/B0D9TSG6VB) | ≈1,40 € |
| 1 | Regulador LDO AP2112K-3.3TRG1, SOT-23-5 — MSKSEMI, la pieza exacta del diseño de la PCB de referencia (LCSC C22365427) | [LCSC](https://www.lcsc.com/product-detail/C22365427.html) | ≈0,08 € _(+ envío/aranceles desde LCSC)_ |
| 1 | Mini interruptor deslizante SPDT, 3 pines (en los pads POWER, o cableado a la pared de la carcasa) — 1 de un kit VEXUNGA de 80 piezas (8 tipos) | [Amazon.es](https://www.amazon.es/dp/B0FG2TSLFC) | ≈0,13 € |
| 1 | Batería LiPo 1S **EEMB LP603449**, 3,7 V 1100 mAh, PCM integrado, conector JST-PH 2.0 — ¼ de un pack de 4 | [Amazon.es](https://www.amazon.es/s?k=EEMB+LP603449) | ≈6,50 € |
| 1 | Cable JST-PH 2.0 2 pines **macho**, 10 cm, 22 AWG — 1 de un pack de 40+40 | [Amazon.es](https://www.amazon.es/dp/B0G5Y61VP3) | ≈0,21 € |
| 4 + 8 | Separadores de 15 mm **impresos en 3D en PETG** (diseño pendiente) + tornillos M2×4 avellanados | — | — |

**Coste aprox. por unidad: ≈ 37,24 €** _(placa principal ≈ 28,92 € + alimentación ≈ 8,32 €; sin contar envío/aranceles, los separadores impresos, consumibles ni herramientas)._

### Consumibles (compartidos entre unidades)

Cinta kapton 10 mm · cinta de doble cara de espuma de 1 mm (apoyo de la OLED) · cinta de doble cara fina PET (3M 9088, para fijar la batería) · estaño sin plomo de 0,8 mm con núcleo de flux · alcohol isopropílico 99 % (limpieza de flux).

> ⚠️ **Nota sobre el módulo microSD:** esta placa necesita el módulo **mini de 3.3 V** con el orden de pines `3V3 · CS · MOSI · CLK · MISO · GND` (VCC y GND en extremos opuestos). El típico adaptador grande "Micro SD Card Adapter" (orden `CS·SCK·MOSI·MISO·VCC·GND`, con conversor de nivel de 5 V) **no** encaja en este footprint. **Prueba cada módulo antes de soldarlo** — ver las [Notas de montaje](docs/ASSEMBLY-NOTES.es.md).

> ⚠️ **Nota sobre el ESP32:** solo encaja el DevKit de 38 pines **ancho** (filas de pines a ~25 mm). Las placas "narrow" de 38 pines (~25,5 mm de ancho, filas a ~22,5 mm) **no** encajan.

> ⚠️ **Nota sobre la batería:** tiene que medir ≤ ~35 mm de ancho y ≈ 6 mm de grosor para caber detrás de la back plate. Comprueba el **número de modelo** en la ficha técnica, no solo el título (un anuncio titulado "503449" era en realidad una **603449** de 6,3 mm). La polaridad de los conectores JST-PH no está estandarizada — **mídela** (rojo = +) antes de conectar.

<details>
<summary>Diferencias de ESPectro-0 (prototipo)</summary>

ESPectro-0 usa un ESP32 Dev Kit de AZDelivery ([B0DHY22H5B](https://www.amazon.es/dp/B0DHY22H5B), 15,04 €, ya no disponible), **módulos** emisor/receptor IR ([Bricogeek](https://tienda.bricogeek.com/sensores-luz-infrarrojos/2122-kit-emisor-y-receptor-ir-38khz-940nm.html), 2,80 €) y no lleva batería (se alimenta por USB-C). Coste aprox.: ≈ 39,46 €.
</details>

## Guía de cableado

Pinouts completos, detalles de cableado y lecciones aprendidas del montaje
del prototipo ESPectro-0 están documentados aquí:

📄 [Notas de montaje (ES)](docs/ASSEMBLY-NOTES.es.md) · [Assembly Notes (EN)](docs/ASSEMBLY-NOTES.md)

### Display OLED (SH1106, I²C) — ✅ Soldado y verificado

| Pin del display | GPIO del ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | G21 |
| SCL | G22 |

### Pulsadores de navegación — ✅ Soldado y verificado

Cada pulsador conecta una pata al GPIO indicado y la otra a GND (el firmware usa pull-ups internas).

| Función | GPIO del ESP32 |
|---|---|
| UP | G27 |
| DOWN | G26 |
| OK | G33 |
| BACK | G32 |

### Módulo CC1101 433MHz (SPI) — ✅ Soldado y verificado

| Pin del CC1101 | GPIO del ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SCK | G18 |
| MOSI | G23 |
| MISO | G19 |
| CSN (CS) | G5 |
| GDO0 | G4 |

### Módulo microSD (bus SPI dedicado) — ✅ Soldado y verificado

| Pin del módulo SD | GPIO del ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| CS | G15 |
| MOSI | G13 |
| SCK (CLK) | G14 |
| MISO | G17 |

> La tarjeta SD funciona con su propia instancia SPI dedicada en firmware (`sdSPI`), independiente del bus SPI hardware del CC1101 de arriba — no comparten pines.

### Emisor / receptor IR — ✅ Soldado y verificado

| Señal | GPIO del ESP32 |
|---|---|
| IR TX (emisor) | G16 |
| IR RX (receptor) | G35 |


## Problemas conocidos y decisiones de diseño

**Prototipado en breadboard — descartado.** El prototipado inicial usaba dos breadboards de 830 puntos con jumpers DuPont Hembra-Hembra directos al header del ESP32. Se abandonó tras fallos de contacto repetidos en los pines del header — el ajuste por fricción se degradaba rápido con el uso normal, haciendo la placa poco fiable más allá de pruebas cortas de banco.

**Resuelto: PCB de referencia oficial en lugar de diseño propio o perfboard.** En vez de diseñar una PCB desde cero o pasar a perfboard con soldadura manual, este montaje usa la **PCB de referencia oficial de ESP-HACK**, cuyos archivos Gerber publica el propio autor del firmware en la carpeta `/others` del repositorio original (diseño acreditado a **Teapot174** y **Dripside**). Reutilizar el diseño de referencia ya probado:

- garantiza que el pinout físico coincide exactamente con el mapa de GPIO del firmware (`src/CONFIG.h`), sin riesgo de descuadre entre cableado y firmware,
- ahorra por completo el tiempo de diseño y revisión de la PCB,
- se beneficia del uso previo de ese mismo diseño por la comunidad.

Las placas se pidieron a través de **JLCPCB**, con una llegada estimada de **7 a 10 días hábiles**.

> **Nota sobre la reutilización:** los archivos Gerber no son un diseño propio de este repositorio — pertenecen al proyecto original ESP-HACK. Si los incorporas a tu propio repo en lugar de solo enlazar a la fuente, mantén la atribución original y revisa la licencia del repositorio original antes de redistribuirlos.

📄 **Notas de montaje completas:** [Notas de montaje (ES)](docs/ASSEMBLY-NOTES.es.md) · [Assembly Notes (EN)](docs/ASSEMBLY-NOTES.md)

## Hunt — Reconocimiento BLE

Una sección del menú principal (icono de zorro) que convierte ESPectro en una herramienta **pasiva** de reconocimiento Bluetooth LE:

- **Escáner BLE** — lista los dispositivos BLE cercanos por señal, con company ID, service UUIDs y una etiqueta de clasificación automática.
- **Fox Hunt** — elige un dispositivo y localízalo por RSSI (lectura grande, barra de proximidad, tendencia CALIENTE/FRÍO).
- **Detección de rastreadores** — marca AirTag/Find My, Tile, Samsung SmartTag, Google Find My Device, Chipolo, Pebblebee, el estándar anti-stalking genérico DULT, Flipper Zero y cámaras Flock Safety.

> **⚠️ Solo escucha.** Hunt nunca transmite; las etiquetas son pistas, no pruebas (los anuncios BLE no están autenticados). Para barridos anti-stalking defensivos y aprendizaje, no para rastrear personas.

📄 Detalles completos: [docs/BLE-HUNT.es.md](docs/BLE-HUNT.es.md)

## MCP — Control por lenguaje natural (local-first)

El firmware expone una pequeña API de comandos JSON (un único despachador sobre
**USB** hoy; Wi-Fi / SoftAP en camino) para que un asistente de IA pueda pilotar
el dispositivo en lenguaje natural — todo autoalojado, sin nube. Capacidades
actuales:

- `ping` — comprobación de dispositivo / firmware
- `ble_scan`, `ble_track` — el escáner Hunt y el Fox Hunt, expuestos a la IA
- `wifi_scan` — redes 2.4 GHz cercanas (SSID, BSSID, RSSI, canal, cifrado)
- `ir_list`, `ir_send`, `ir_read`, `ir_tvbgone` — infrarrojos desde la SD
  **(beta — sin probar en campo todavía)**

El servidor MCP de acompañamiento y su guía llegarán en una versión posterior.
Todo lo anterior es **de reconocimiento y pasivo**, sujeto al
[Aviso legal](#aviso-legal) de más abajo.

## Instalación del firmware

El firmware de ESPectro está en este repo, en [`firmware/`](firmware/). Es un
fork de [ESP-HACK](https://github.com/Teapot174/ESP-HACK) de **Teapot174** —
ver [`firmware/NOTICE.md`](firmware/NOTICE.md) para atribución y cambios.

### Requisitos previos

- [VS Code](https://code.visualstudio.com/) con la extensión **PlatformIO**
  (o PlatformIO Core / CLI `pio`)
- Un **cable USB-C de datos** (no solo de carga)
- Driver USB-a-UART si tu placa lo necesita (CP2102 o CH340)

### Pasos

1. Clona este repositorio y entra en la carpeta del firmware:
   ```bash
   git clone https://github.com/lank-one/ESPectro.git
   cd ESPectro/firmware
   ```
2. Abre la carpeta `firmware/` en **VS Code** (PlatformIO la detecta solo).
3. Conecta el ESP32 por USB-C y confirma que se detecta:
   ```bash
   pio device list
   ```
4. Compila y flashea con el entorno **SH1106**:
   ```bash
   pio run -e SH1106 --target upload
   ```
   (En la barra de PlatformIO también puedes darle a **Upload** — compila y
   flashea de una.)
5. *(Opcional)* Abre el monitor serie: `pio device monitor`
6. *(Opcional)* Prepara la microSD — ver las
   [Notas de montaje](docs/ASSEMBLY-NOTES.es.md) y el
   [README del firmware](firmware/README.md).

> Si el flasheo falla con *"chip stopped responding"*, reintenta, usa un buen
> cable de datos en un puerto USB directo, y añade `upload_speed = 115200` al
> `platformio.ini`.

## Aviso legal

Este proyecto es una guía de construcción de hardware para un dispositivo que ejecuta el firmware de terceros y de código abierto **ESP-HACK**. Se publica estrictamente con fines educativos y de investigación de seguridad autorizada.

Al construir y/o usar este dispositivo, aceptas lo siguiente, que refleja el propio disclaimer del proyecto original:

> "Este firmware está diseñado exclusivamente para fines de investigación y pruebas de hardware. Al usar el firmware, debes cumplir con las leyes de tu región. El creador del firmware no se hace responsable de tus acciones."

Además:

- **Eres el único responsable del uso que le des a este dispositivo.** Utilízalo únicamente contra sistemas, redes y dispositivos RF que sean de tu propiedad o para los que tengas autorización explícita y por escrito.
- **El jamming (interferencia de señal) es ilegal en la mayoría de jurisdicciones**, y el propio autor del firmware original lo señala explícitamente como tal. Cualquier funcionalidad de ESP-HACK en Sub-GHz o NRF24 que constituya jamming está presente en el firmware únicamente con fines de documentación/investigación en laboratorio y **no debe usarse** para interrumpir servicios de radio con licencia, comunicaciones de emergencia, ni ningún equipo de terceros.
- **Las funciones disruptivas de Wi-Fi y Bluetooth** (deautenticación, beacon spam, BLE spam, evil portal, etc.) pueden vulnerar leyes de telecomunicaciones y de uso indebido informático en muchos países, incluso en redes que creas "abandonadas" o "públicas". Confirma que tienes autorización antes de usarlas.
- **Las funciones de emulación/clonado de RFID, iButton o NFC** pueden estar reguladas según tu jurisdicción y el tipo de credencial. No clones ni emules credenciales de acceso para las que no tengas autorización.
- El autor de este repositorio (la documentación de construcción del hardware) **no es el desarrollador de ESP-HACK** y no asume ninguna responsabilidad sobre el uso que terceros hagan del firmware o del dispositivo montado.
- Este proyecto se publica únicamente con fines de investigación y educativos. **El autor no se hace responsable de un mal uso, daños o consecuencias legales derivadas de la construcción o el funcionamiento de este dispositivo.**

Si tienes dudas sobre si un caso de uso concreto es legal en tu país, consulta la normativa local de telecomunicaciones y de uso indebido informático, o a un profesional legal cualificado, antes de proceder.

## Créditos

- **Firmware:** [ESP-HACK](https://github.com/Teapot174/ESP-HACK) de Teapot174, licenciado bajo AGPL-3.0
- **Diseño de la PCB de referencia:** Teapot174 y Dripside — archivos Gerber publicados en la carpeta `/others` del repositorio original
- **Montaje de hardware, documentación de cableado y este repositorio:** [lank-one](https://github.com/lank-one)

## Sponsors

Consulta quién patrocina ESPectro actualmente en la [página de GitHub Sponsors →](https://github.com/sponsors/lank-one)

## Licencia

Este repositorio contiene dos partes con licencias distintas:

- **Documentación, notas de hardware y branding** (todo lo que está fuera de
  `firmware/`): bajo **Licencia MIT** — ver [`LICENSE`](LICENSE).
- **Firmware** (la carpeta `firmware/`): bajo
  **GNU Affero General Public License v3.0 (AGPL-3.0)** — ver
  [`firmware/LICENSE`](firmware/LICENSE). Es un fork de
  [ESP-HACK](https://github.com/Teapot174/ESP-HACK) de **Teapot174** y
  hereda su licencia. Ver [`firmware/NOTICE.md`](firmware/NOTICE.md) para la
  atribución y la lista de cambios.

