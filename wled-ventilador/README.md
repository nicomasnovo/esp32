# WLED para ventilador con LEDs

ESP32 con [WLED](https://kno.wled.ge) para controlar los LEDs direccionables (ARGB de 5 V) de un ventilador de 12 V. Por ahora solo se controlan los LEDs; el motor del ventilador no se usa.

## Hardware

- **ESP32 clásica** (ESP32-D0WDQ6 rev 1.0, 4 MB de flash), por USB en `/dev/cu.usbserial-0001`.
- **Ventilador de 12 V con LEDs ARGB de 5 V.** Los LEDs suelen venir en un conector aparte de 3 pines: **5V, DATA (D o DIN) y GND**. Revisá en el ventilador cuál es cuál; el pin del medio no siempre es el de datos.

### Conexiones

| LEDs del ventilador | Conectar a | Nota |
|---|---|---|
| DATA | **GPIO27** de la ESP32 | idealmente con una resistencia de 220 a 470 Ω en serie |
| 5V | fuente de 5 V | **no** al pin 3V3 de la ESP32 |
| GND | GND de la fuente **y** GND de la ESP32 | la tierra común es obligatoria, sin ella los datos no llegan |

- **Alimentación de los LEDs:** un ventilador trae pocos LEDs (unos 8 a 24). Con la ESP32 enchufada al USB, se pueden alimentar desde el pin **VIN/5V** de la placa, que entrega los 5 V del USB. Si son más LEDs, o se ven con brillo raro, conviene una fuente de 5 V aparte.
- **El conector de 12 V del motor no se conecta** por ahora. Nunca le pongas 12 V al conector de los LEDs: se queman.
- La ESP32 envía los datos a 3,3 V y los LEDs esperan 5 V. Con cables cortos casi siempre funciona igual. Si los LEDs parpadean o muestran colores al azar, agregá un adaptador de nivel (por ejemplo un 74AHCT125).

## Instalar WLED

```sh
./flash.sh
```

El script descarga WLED (16.0.1 por defecto) y los archivos de arranque del instalador oficial, **borra toda la memoria** de la ESP32 y graba:

| Dirección | Archivo |
|---|---|
| 0x1000 | bootloader (del instalador web de WLED; esptool lo ajusta a 4 MB) |
| 0x8000 | tabla de particiones de 4 MB |
| 0x10000 | `WLED_<versión>_ESP32.bin` |

Los archivos quedan en `firmware/`, que no se guarda en git. Para otra versión u otro puerto: `WLED=16.0.1 PORT=/dev/cu.xxx ./flash.sh`.

Más adelante, las actualizaciones se pueden hacer por WiFi desde WLED (Config → Security & Updates → Manual OTA Update), sin cable.

## Configurar WLED (primera vez)

1. Al arrancar sin WiFi configurado, WLED crea la red **`WLED-AP`** (clave **`wled1234`**). Conectate desde el celular o la Mac y abrí **http://4.3.2.1**.
2. **Config → WiFi Setup:** elegí tu red WiFi y su clave, y guardá. La ESP32 se reinicia y se conecta a tu red. Después se la encuentra en **http://wled.local**, en la app WLED (iOS o Android) o por la IP que le dé el router.
3. **Config → LED Preferences**, en la salida de LEDs:
   - **Tipo:** WS281x. Casi todos los ventiladores ARGB usan WS2812B; si los colores salen cambiados, probá otro orden de color (GRB o RGB).
   - **GPIO:** **27**.
   - **Cantidad:** los LEDs del ventilador (contalos, o probá con 12 o 16 y ajustá).
   - **Límite de corriente (ABL):** dejalo activado, unos 500 mA si se alimenta desde el USB.
4. Guardá. Desde la pantalla principal se eligen colores y efectos.
