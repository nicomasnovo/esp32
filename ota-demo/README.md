# ESP32 OTA Demo

Proyecto para actualizar ESP32 por WiFi (OTA) con pantalla TFT ST7735.

## Hardware

- **ESP32-D0WD-V3** (4MB flash)
- **Pantalla TFT 0.96" ST7735** 80x160 pixels

### Conexiones TFT

| TFT Pin | ESP32 GPIO | Nota |
|---------|------------|------|
| GND | GND | |
| VCC | 3V3 | |
| SCL | GPIO18 (D18) | SPI Clock |
| SDA | GPIO23 (D23) | SPI MOSI |
| RES | GPIO4 (D4) | Reset |
| DC | GPIO2 (D2) | Data/Command |
| CS | GPIO5 (D5) | Chip Select |
| BLK | 3V3 | Backlight |

## Software

### Configuración WiFi

Editar `src/config.h` con tus credenciales:

```cpp
#define WIFI_SSID "TU_RED"
#define WIFI_PASS "TU_PASSWORD"
```

**Importante:** Este archivo está en `.gitignore` para no subir credenciales al repo.

### Compilar y subir

```bash
# Por USB (primera vez)
pio run -e esp32dev -t upload

# Por OTA (sin cables)
pio run -e esp32dev-ota -t upload
```

### Comandos útiles

| Acción | Comando |
|--------|---------|
| Compilar | `pio run -e esp32dev` |
| Subir por USB | `pio run -e esp32dev -t upload` |
| Subir por OTA | `pio run -e esp32dev-ota -t upload` |
| Monitor serial | `pio device monitor -p /dev/cu.usbserial-0001` |

## OTA (Over-The-Air)

Una vez flasheado el firmware inicial por USB, la ESP32 queda lista para recibir actualizaciones por WiFi.

- **Puerto OTA:** 3232
- **Password:** `ota123` (configurable en `config.h`)
- **La IP se muestra en la pantalla TFT al iniciar**

## Notas técnicas

### Pantalla TFT ST7735

Se usa `INITR_BLACKTAB` para pantallas 80x160. Si ves líneas en los bordes, probar:

```cpp
tft.initR(INITR_GREENTAB);  // Alternativa 1
tft.initR(INITR_REDTAB);    // Alternativa 2
tft.initR(INITR_BLACKTAB);  // Recomendado
```

La rotación `setRotation(1)` pone la pantalla horizontal.

## Dependencias

- PlatformIO Core 6.2+
- Adafruit GFX Library
- Adafruit ST7735 Library
