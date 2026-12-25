# ESPectro — Notas de montaje y lecciones aprendidas

Notas sacadas a pulso montando **ESPectro-0** (el prototipo), para que las
siguientes unidades vayan sobre ruedas. ESPectro usa la PCB de referencia de
2 placas de **ESP-HACK** (por **Teapot174**), con firmware ESPectro (un fork —
ver la carpeta `firmware/`).

---

## 1. La PCB (diseño de 2 placas)

La PCB de referencia son **dos placas unidas por una muesca (V-score)**,
pensadas para **separarse y apilarse (sándwich)**, conectadas por headers
placa-a-placa:

- **Placa principal** (`esp-hack`): OLED y botones por delante; ESP32, SD,
  CC1101, IR y los pads BAT por detrás.
- **Back plate** (alimentación): cargador TP4056 (IN± / OUT±), regulador
  AP2112K de 3,3 V, interruptor POWER y los pads `+ −` que van al BAT de la
  placa principal.

La back plate se apila **detrás** de la placa principal con la misma
orientación (por traslación, sin darle la vuelta): los agujeros M2 de las
esquinas coinciden y sus pads `+ −` quedan sobre los pads BAT. Su cara de
componentes mira al ESP32; la batería va en su cara exterior.

> **ESPectro-0 se dejó SIN separar** (panel plano) → queda **más grande**. Para
> las siguientes unidades, **separa por el V-score y apila** para un dispositivo
> compacto como la foto de referencia.

Los **agujeros de montaje** de los módulos y la placa son para tornillos/
separadores — úsalos para fijar los módulos en la carcasa.

---

## 2. Módulo microSD — el fallo nº1 ⚠️

La placa necesita el módulo **mini de 3.3 V** con el orden de pines
**`3V3 · CS · MOSI · CLK · MISO · GND`** (VCC y GND en extremos opuestos).

- **NO** uses el adaptador grande "Micro SD Card Adapter" (conversor de 5 V,
  orden `CS·SCK·MOSI·MISO·VCC·GND`) — no encaja en el footprint.
- **Cuidado con los módulos mini de pinout espejado.** Algunos traen los
  **mismos pines en orden inverso**. Al cuadrarlos con la serigrafía obligan a
  girar 180°, y el cuerpo **choca con el zócalo del CC1101**.
  - **Solución A (recomendada):** compra el módulo exacto del BOM
    (AliExpress `32674518514`) — enchufa directo, orientación correcta.
  - **Solución B (lo que hizo ESPectro-0):** desuelda el header del módulo y
    **resuéldalo en la cara contraria** → el módulo enchufa "espejado", lo que
    corrige el orden de pines **y** deja el cuerpo libre del CC1101. Verifica
    con continuidad antes de soldar: `3V3·CS·MOSI·CLK·MISO·GND` debe casar por
    nombre (CS↔G15, MOSI↔G13, CLK↔G14, MISO↔G17).
- **Prueba cada módulo ANTES de soldarlo** (ESP32 suelto + 6 cables Dupont +
  un pequeño programa de prueba con `SD.begin()`). Una vez soldado, el lector
  queda con la chapa contra la PCB y no se puede ni ver ni presionar. En un
  lote de 8 módulos, **2 salieron muertos** y algunos solo leían presionando la
  chapa — usa solo los que leen a la primera. Síntoma de lector muerto:
  `sdCommand(): Card Failed! cmd: 0x00` aunque 3,3 V, continuidad y FAT32 estén
  bien. (Que MISO mida ~10 kΩ a 3V3 es el pull-up del módulo — normal.)
- **Tarjetas:** formatea en **FAT32** (usa el *SD Card Formatter* oficial). Las
  tarjetas viejas/pequeñas (2 GB) pueden fallar al iniciar — usa una **SDHC**
  moderna (16 GB funcionó). El firmware crea sus carpetas al primer arranque. El
  boot logo va en `/bootlogo`.

**Cableado SD:** `3V3→3V3 · CS→G15 · MOSI→G13 · CLK→G14 · MISO→G17 · GND→GND`.

---

## 3. CC1101 (SubGHz) + colisión con la SD

Con la variante de SD equivocada, la SD y el CC1101 **se pelean por el mismo
sitio**. En ESPectro-0 el **CC1101 se relocalizó con 7 cables** (la SD se quedó
en su zócalo). Con el módulo SD correcto, revisa si el CC1101 enchufa directo
antes de cablear.

**Pinout CC1101 (pin módulo → ESP32):**

| Pin | Función | GPIO |
|----|----------|------|
| 1 | GND | GND |
| 2 | VCC | 3V3 |
| 3 | GDO0 | G4 |
| 4 | CSN | G5 |
| 5 | SCK | G18 |
| 6 | MOSI | G23 |
| 7 | MISO | G19 |
| 8 | GDO2 | *(sin conectar)* |

- La **antena tiene que salir de la carcasa** — monta el módulo en un borde.
- Cables SPI **cortos** y verifica continuidad por función antes de alimentar.
- Error **`0x001`** en pantalla = CC1101 no detectado (mal contacto / cableado).

---

## 4. Emisor y receptor IR

- **IR-TX (emisor, LED transparente)** → **G16** (+ VCC 3V3, GND)
- **IR-RX (receptor, domo negro)** → **G35** (+ VCC 3V3, GND)

> El orden de pines de los módulos IR **varía según la marca** — cablea **por
> nombre**, no por posición, y verifica continuidad (SIG↔G16, OUT↔G35). Para las
> siguientes unidades, busca módulos IR con pinout/tamaño que encajen para
> evitar cablear a mano.

**Las unidades compactas (ESPectro-1+) usan componentes sueltos** en vez de
módulos:
- **RX:** VS1838B, de pie, con la cúpula hacia el borde del V-score.
- **TX:** LED IR 940 nm 5 mm + resistencia de **100–220 Ω** en serie en el
  ánodo (pata larga → resistencia → DAT; pata corta → pad cuadrado GND). El
  pad VCC de la huella del TX queda libre. Alcance: unos metros.

**Pruebas:** TV-B-Gone → apunta el emisor a la **cámara frontal del móvil**,
debe verse parpadear (es invisible al ojo). IR Read → apunta un mando de la tele
al receptor, captura el código (necesita la SD funcionando).

---

## 5. Alimentación

- **ESPectro-0** **no tiene batería** → se alimenta por el **USB-C** del ESP32
  (powerbank o USB). Algunas powerbanks se **auto-apagan** con poco consumo —
  usa una que se mantenga encendida.
- **ESPectro-1+** funcionan con una **LiPo 1S** (EEMB LP603449, 1100 mAh, PCM
  integrado) pegada en la cara exterior de la back plate y enchufada a un
  cable JST-PH 2.0 macho soldado a la back plate — sin soldar nada en la
  batería.
- **La carga** se hace por el **USB-C del propio módulo TP4056** (LED rojo =
  cargando, azul/verde = cargada), **no** por el USB del ESP32. La carcasa
  necesita un hueco para ese puerto.
- **Flasheo:** pon el interruptor POWER en **OFF** antes de flashear por el USB
  del ESP32 (si no, hay dos reguladores en la misma línea de 3,3 V).
- El firmware upstream **no mide la batería** (no hay lectura ADC; el HID
  Bluetooth anuncia un 100 % fijo). Un divisor de tensión a un pin ADC libre
  es una mejora prevista para ESPectro.

---

## 6. Compilar y flashear (PlatformIO)

- Abre la carpeta `firmware/` en VS Code + PlatformIO. Entorno: **SH1106**.
- **Upload** (→) compila y flashea.
- Si el flasheo falla con **"chip stopped responding"**: reintenta, añade
  `upload_speed = 115200` al `platformio.ini`, y usa un buen cable USB de datos
  en un puerto **directo** (no un hub). Un *brown-out* con periféricos
  conectados también puede causarlo.

---

## 7. Consejos de cableado

- Encinta los módulos en **bloque** y agrupa los cables con **bridas** (no las
  aprietes a tope cerca de las soldaduras — deja holgura / strain relief).
- **Aísla** (Kapton/cinta) debajo de cualquier módulo apoyado sobre zonas de
  PCB con pistas expuestas (p. ej. la zona BAT) para evitar cortos.

---

## 8. Firmware

El firmware de ESPectro es un **fork de ESP-HACK (AGPL-3.0)** con marca
ESPectro: gráficos de fantasma sustituyendo a los delfines del Flipper, menú
Pages como estilo de fábrica, menú GPIO eliminado (no hay módulos GPIO), y las
pantallas de About / error SD / SubGHz / IR tematizadas. Ver `firmware/NOTICE.md`.
