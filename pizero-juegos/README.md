# Juegos en Raspberry Pi Zero W (bare metal)

Consola de mesa táctil con juegos y utilidades, ordenados en 3 categorías:

- **Juegos:** Bingo, Gato (tateti para 2 jugadores) y Mayor o menor.
- **Tiempo:** Cronómetro y Cuenta regresiva.
- **Utilidades:** Dados, Moneda (cara o sello), Contadores (anotador de 2 equipos) y Sorteo.

Corre **sin sistema operativo** (bare metal, con la librería [Circle](https://github.com/rsta2/circle)). Prende en pocos segundos y, como nunca escribe en la SD, se puede desenchufar en cualquier momento sin riesgo de dañarla.

## Hardware

- **Raspberry Pi Zero W v1.1**
- **Pantalla táctil GPIO de 3,5"** (tipo Waveshare 3.5" A / "MPI3501"), 480x320
  - Controlador de pantalla **ILI9486**, por SPI0 CE0 a 16 MHz
  - Táctil **XPT2046**, por SPI0 CE1 a 1 MHz

| Señal | GPIO | Pin físico |
|---|---|---|
| LCD DC | 24 | 18 |
| LCD RESET | 25 | 22 |
| LCD CS | 8 (CE0) | 24 |
| Táctil CS | 7 (CE1) | 26 |
| Táctil IRQ (activo en bajo) | 17 | 11 |
| SPI MOSI / MISO / SCLK | 10 / 9 / 11 | 19 / 21 / 23 |

La pantalla se enchufa directo sobre el GPIO de la Pi.

## Juegos y uso

Al prender aparece el **INICIO**, con las 3 categorías y sus íconos (JUEGOS con un dado, TIEMPO con un reloj, UTILIDADES con una calculadora) y un botón **AJUSTAR TOQUE** arriba a la derecha. Al tocar una categoría aparecen sus juegos, cada uno con su ícono; **VOLVER** (o mantener 5 segundos) regresa al inicio.

En todos los juegos:

- El botón **MENU** (arriba a la izquierda) vuelve a la categoría del juego.
- **Mantener apretado 5 segundos** en cualquier parte también vuelve a la categoría.
- Cada juego recuerda dónde quedó mientras la Pi esté prendida. Al apagarla se borra todo.
- Los botones de borrado (**NUEVO**, **REINICIAR**) piden un segundo toque ("SEGURO?"). Si no hay segundo toque, se cancelan solos a los 3 segundos.

| Juego | Cómo funciona |
|---|---|
| **Bingo** | Saca números del 1 al 90 sin repetir. Al tocar la pantalla, los números giran entre 3 y 10 segundos (al azar) hasta que se detiene uno. A la derecha hay una grilla con los números que ya salieron. **NUEVO** empieza otra partida. Al entrar pregunta si se juega **con voz** (ver abajo). Usa el generador de números aleatorios por hardware de la Pi. |
| **Contadores** | Anotador para dos equipos, NOSOTROS y ELLOS, con botones **+1** y **-1**. Los puntajes van de 0 a 99. |
| **Gato** | Tateti para 2 personas: X (amarilla) contra O (blanca). Muestra el turno y el marcador de X, O y empates. Cuando la partida termina, un toque empieza otra, y comienza el otro jugador. |
| **Dados** | Dados D4, D6, D8, D10, D12, D20 o D100, de 1 a 6 a la vez (botones − y +). LANZAR, o tocar la zona de los dados, los tira todos juntos con una animación corta. Muestra cada resultado y la suma. |
| **Mayor o menor** | Hay una carta a la vista (de A a K). Elegí si la siguiente será MAYOR o MENOR: cada acierto suma un punto y la carta nueva pasa a ser la de la vista. Si sale igual, no pasa nada; si fallás, se pierde la racha. Guarda el récord. **NUEVA** empieza otra partida. |
| **Cronómetro** | Minutos, segundos y décimas, en números grandes. INICIAR, PAUSA y SEGUIR en el botón grande. Mientras corre, **VUELTA** marca vueltas (se ven las últimas 4 con su duración); en pausa, ese botón pasa a **REINICIAR**. Sigue contando aunque vayas al menú. |
| **Moneda** | Cara o sello. Al LANZAR (o tocar la moneda), gira en el aire: se agranda al subir, se achica al caer y se va frenando. **Cada lanzamiento tarda distinto, entre 2 y 5 segundos.** Cara es dorada y sello plateado; lleva la cuenta de cuántas caras y sellos salieron (REINICIAR, con dos toques, la borra). |
| **Sorteo** | Saca un número al azar del 1 al N, **sin repetir** hasta REINICIAR (para rifas, turnos o quién empieza). N va de 2 a 99 con los botones −10, −1, +1 y +10; cambiarlo empieza de nuevo. Muestra cuántos salieron y los últimos 8. Se sortea con SORTEAR o tocando el número grande. |
| **Cuenta regresiva** | Tiempos fijos de 15 s, 30 s, 1 min, 1:30 y 2 min, o a mano con −1M, −10S, +10S y +1M (de 5 s a 9:59). Se puede pausar y SEGUIR. Al llegar a 0, la pantalla parpadea con "TIEMPO!": **REPETIR** arranca de nuevo el mismo tiempo y **LISTO** lo deja listo para iniciar. |

### La voz del bingo

Un locutor argentino canta cada número por un **parlante Bluetooth**, usando el Bluetooth de la propia Pi. No hay que conectar nada.

- Al entrar al bingo se elige **CON VOZ** o **SIN VOZ**. Con SIN VOZ no hace falta el parlante.
- CON VOZ busca el parlante **`5775`** y empieza cuando conecta. Con **JUGAR SIN ESPERAR** se juega igual, y la voz se suma cuando aparezca el parlante.
- Si se saca otro número antes de que termine, corta y canta el nuevo.
- Para usar otro parlante, cambiá `VOZ_PARLANTE` en `bt/voz_motor.h`.
- Si no conecta, revisá que el parlante no esté tomado por un celular.

Los audios se generan en la Mac con `tts/` y se juntan en `sd/audios.bin`:

```sh
# 1. editar la frase en tts/frases.json
./tts/generar.sh 13 26          # 2. rehacer esos números (la primera vez baja 3,7 GB de modelos)
python3 bt/empaquetar.py        # 3. armar sd/audios.bin; necesita los 92 WAV en tts/audios/
```

La voz es Chatterbox (gratis, corre en la Mac) imitando `tts/referencia.wav`, un hablante argentino de [OpenSLR SLR61](https://www.openslr.org/61/) (CC BY-SA 4.0). El firmware de la Pi lo carga en la memoria al encender (línea `initramfs` de `config.txt`).

### Calibrar el táctil

Si los toques caen corridos, tocá **AJUSTAR TOQUE** en el inicio (o mantené apretado 5 segundos en el inicio, por si el táctil está tan corrido que no le acertás al botón):

1. Tocá las 3 cruces que van apareciendo.
2. Aparece una pantalla de prueba: tocá en cualquier parte y revisá que la marca caiga donde tocaste.
3. **LISTO** vuelve al inicio.

La calibración se pierde al apagar. Para dejarla fija, anotá la línea `CAL s a0 a1 b0 b1` que aparece arriba en la pantalla de prueba y copiá esos números en `TOUCH_DEF_*` en `app/touch.h`. Los valores actuales son `CAL 1 3936 227 268 3880`, los típicos de esta pantalla.

## Estructura

```
app/        código fuente (C++ con Circle)
  kernel.*    inicio, categorías y calibración
  lcd.*       driver de la pantalla ILI9486 (rectángulos, texto, líneas, círculos)
  touch.*     driver del táctil XPT2046 (mediana de 7 lecturas, toque y mantener)
  games.h     funciones compartidas: botón MENU, confirmación "SEGURO?"
  icons.*     íconos de los menús (dibujados con rectángulos, círculos y líneas)
  bingo.cpp, gato.cpp, mayor.cpp, crono.cpp, dados.cpp, moneda.cpp, sorteo.cpp
  reloj.cpp   cuenta regresiva
  cartas.cpp  contadores (anotador NOSOTROS / ELLOS)
  voz.*       la pregunta con voz / sin voz y qué dice el locutor
bt/         Bluetooth: chip de la Pi, conexión al parlante, audios (usa BTstack: solo uso personal, no comercial)
  prueba/     programa aparte que solo se conecta al parlante y dice el 22, para diagnóstico;
              simular.py lo corre en la Mac con un parlante simulado (requiere qemu)
tts/        genera los audios del locutor en la Mac (frases.json, generar.sh)
sd/         contenido listo para la microSD (firmware de arranque, kernel.img y audios.bin)
sim/        simulador para la Mac: emula la pantalla y el táctil, y guarda PNGs
setup.sh    descarga y compila Circle (solo la primera vez)
build.sh    compila y deja sd/kernel.img actualizado
sim.sh      corre el simulador
```

`circle/` y `btstack/` no se guardan: los descarga `setup.sh`. `sd/audios.bin` sí se guarda, porque las voces no salen iguales si se generan de nuevo.

## Compilar

Se necesita el [Arm GNU Toolchain](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads) `arm-none-eabi`. Se probó con la versión 15.2.rel1 para darwin-arm64, en `~/toolchains/`.

```sh
./setup.sh      # solo la primera vez (TOOLCHAIN=/otra/ruta ./setup.sh si está en otro lugar)
./build.sh      # deja sd/kernel.img
```

## Probar en el simulador (antes de pasarlo a la SD)

```sh
./sim.sh                          # pantalla inicial -> sim/out/00-inicio.png
./sim.sh 240,90 240,90 240,250 300,200 h  # bingo SIN VOZ, sacar un número; tocar en (x,y), "h" = mantener 5 s
./sim.sh 240,180 240,180 50,208 150,277 w8  # "wN" = esperar N segundos
./sim.sh '300,200*5'              # repetir un toque 5 veces (con comillas en zsh)
./sim.sh video 240,90 240,90 240,250 300,200    # además arma sim/out/video.mp4 (requiere ffmpeg)
```

Cada paso guarda una captura en `sim/out/`. Las coordenadas son las de la pantalla, de 480x320.

## Pasar a la microSD

La SD tiene que estar formateada en **FAT32** (MBR) y llevar los archivos de `sd/` en la raíz:

- `bootcode.bin`, `start.elf`, `fixup.dat` y `LICENCE.broadcom`: firmware de arranque de la Pi, del commit `0641c5bf` de raspberrypi/firmware, el que usa Circle.
- `config.txt`: `arm_64bit=0`, `disable_splash=1`, `boot_delay=0`, y la línea `initramfs`, que carga los audios.
- `kernel.img`: el programa.
- `audios.bin`: la voz del bingo (14 MB). Solo hay que copiarlo la primera vez o si cambian los audios.

En esta Mac, `diskutil mount` está bloqueado, así que la SD se monta a mano. Primero confirmá con `diskutil list` qué disco es (acá es `disk4`):

```sh
sudo mkdir -p /private/tmp/bingosd && sudo mount -t msdos /dev/disk4s1 /private/tmp/bingosd \
  && sudo cp ~/workspace/esp32/pizero-juegos/sd/{kernel.img,config.txt,audios.bin} /private/tmp/bingosd/ && sync \
  && sudo diskutil unmount force /private/tmp/bingosd && diskutil eject disk4
```

Para una SD nueva, copiá **todos** los archivos de `sd/`, no solo `kernel.img`.

> Se probó arrancar por USB (rpiboot) para no tener que mover la SD, pero la Mac nunca detectó la Pi con ninguno de los 3 cables. Por eso se trabaja copiando a la SD.

## Ideas pendientes

- Dejar fija la calibración real del táctil.
