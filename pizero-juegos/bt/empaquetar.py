#!/usr/bin/env python3
"""Junta los 92 audios de tts/audios en sd/audios.bin (IMA ADPCM mono, 44100 Hz).

Formato: "VOZ1", cantidad, tamaño de bloque, muestras por bloque; después, por cada audio,
posición y cantidad de muestras. Orden: 0 = inicio, 1..90 = números, 91 = final.
"""
import os, struct, subprocess
from concurrent.futures import ThreadPoolExecutor

AQUI = os.path.dirname(os.path.abspath(__file__))
AUDIOS = os.path.join(AQUI, "../tts/audios")
SALIDA = os.path.join(AQUI, "../sd/audios.bin")
BLOQUE, POR_BLOQUE = 1024, (1024 - 4) * 2 + 1


def convertir(clave):
    ruta = os.path.join(AUDIOS, f"{clave}_1.wav")
    base = ["ffmpeg", "-v", "error", "-i", ruta, "-ac", "1", "-ar", "44100"]
    pcm = subprocess.run(base + ["-f", "s16le", "-"], check=True, capture_output=True).stdout
    muestras = len(pcm) // 2
    # se completa el último bloque con silencio para que ninguno quede cortado
    pcm = pcm.ljust(-(-muestras // POR_BLOQUE) * POR_BLOQUE * 2, b"\0")
    wav = subprocess.run(["ffmpeg", "-v", "error", "-f", "s16le", "-ar", "44100", "-ac", "1", "-i", "-",
                          "-c:a", "adpcm_ima_wav", "-block_size", str(BLOQUE), "-f", "wav", "-"],
                         check=True, capture_output=True, input=pcm).stdout
    datos = wav[wav.index(b"data") + 8:]
    n = len(pcm) // 2 // POR_BLOQUE * BLOQUE
    assert len(datos) >= n, clave
    return datos[:n], muestras


claves = ["inicio"] + [str(n) for n in range(1, 91)] + ["final"]
with ThreadPoolExecutor(8) as ex:
    audios = list(ex.map(convertir, claves))
pos = 16 + 8 * len(audios)
tabla = b""
for datos, muestras in audios:
    tabla += struct.pack("<II", pos, muestras)
    pos += len(datos)
with open(SALIDA, "wb") as f:
    f.write(b"VOZ1" + struct.pack("<III", len(audios), BLOQUE, POR_BLOQUE) + tabla)
    for datos, _ in audios:
        f.write(datos)
print(f"listo: sd/audios.bin, {len(audios)} audios, {pos / 1e6:.1f} MB")
