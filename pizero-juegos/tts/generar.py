#!/usr/bin/env python3
"""Genera los audios del animador del bingo con Chatterbox, en la Mac y sin Internet.

  ./generar.sh            genera los que falten en audios/
  ./generar.sh 22 inicio  regenera solo esos
  ./generar.sh --todo     regenera todos
  ./generar.sh --filtro   rehace los WAV desde audios/crudos/, si cambia FILTRO o RAPIDA

Cada frase de frases.json queda como audios/<clave>_<n>.wav (PCM 16 bits, mono, 32 kHz).
A las de los números se les agrega el resto, con un insulto de la lista "insultos":
"¡Salió el veintidós, <frase>! ¡El veintidós, <insulto>, dos, dos!"

Cada audio se transcribe con whisper para comprobar que se entienda. Si no, se prueba
con otra semilla y queda el mejor; los dudosos se listan al final para escucharlos.
"""
import json
import re
import subprocess
import sys
import tempfile
import unicodedata
from difflib import SequenceMatcher
from pathlib import Path

import huggingface_hub
import mlx.core as mx
import numpy as np
import soundfile as sf

AQUI = Path(__file__).resolve().parent
VOCES = AQUI / "voces"
SALIDA = AQUI / "audios"
# mlx-audio pide este modelo a Internet: usar la copia local
huggingface_hub.snapshot_download = lambda repo_id, **_: str(VOCES / repo_id.split("/")[-1])
from mlx_audio.tts.utils import load_model  # noqa: E402

EMOCION = 1.0   # 0.5 = tranquilo, 1.4 = muy alta (pero habla a los tirones)
CFG = 0.4       # más bajo = más pausado
RAPIDA = False  # True = recorta las pausas y habla 7% más rápido
INTENTOS = 4
FILTRO = (("silenceremove=stop_periods=-1:stop_duration=0.1:stop_threshold=-40dB,atempo=1.07," if RAPIDA else "") +
          "areverse,silenceremove=start_periods=1:start_threshold=-50dB,areverse,"
          "apad=pad_dur=0.15,loudnorm=I=-16:TP=-1.5:LRA=11")

UNIDADES = ("cero uno dos tres cuatro cinco seis siete ocho nueve diez once doce trece catorce "
            "quince dieciséis diecisiete dieciocho diecinueve veinte veintiuno veintidós veintitrés "
            "veinticuatro veinticinco veintiséis veintisiete veintiocho veintinueve").split()
DECENAS = {3: "treinta", 4: "cuarenta", 5: "cincuenta", 6: "sesenta", 7: "setenta", 8: "ochenta", 9: "noventa"}


def palabra(n):
    if n < 30:
        return UNIDADES[n]
    d, u = divmod(n, 10)
    return DECENAS[d] + (f" y {UNIDADES[u]}" if u else "")


def texto_completo(clave, frase, insultos):
    if not clave.isdigit():
        return frase
    n = palabra(int(clave))
    insulto = insultos[(int(clave) - 1) % len(insultos)]
    digitos = ", ".join(palabra(int(c)) for c in clave) if len(clave) == 2 else f"el {n}"
    return f"¡Salió el {n}, {frase}! ¡El {n}, {insulto}, {digitos}!"


def sin_tildes(s):
    return "".join(c for c in unicodedata.normalize("NFD", s.lower()) if not unicodedata.combining(c))


NUMEROS = {sin_tildes(palabra(n)): str(n) for n in range(100)}
RE_NUM = re.compile(r"\b(" + "|".join(sorted(NUMEROS, key=len, reverse=True)) + r")\b")


def normal(s):
    """Solo letras y cifras, con los números en cifras, para comparar con la transcripción."""
    s = re.sub(r"[^a-z0-9]+", " ", sin_tildes(s))
    return RE_NUM.sub(lambda m: NUMEROS[m[1]], s).replace(" ", "")


def evaluar(clave, texto, oido):
    a, b = normal(texto), normal(oido)
    nota = SequenceMatcher(None, a, b, autojunk=False).ratio()
    bien = nota >= 0.88
    if clave.isdigit():
        ini = clave in b[:len("salioel") + len(clave) + 1]
        bien = bien and ini and b.endswith(clave)
        nota += ini + b.endswith(clave)
    return nota, bien


def ejecutar(*args):
    return subprocess.run([str(a) for a in args], check=True, capture_output=True, text=True).stdout


def filtrar(crudo, destino):
    ejecutar("ffmpeg", "-loglevel", "error", "-y", "-i", crudo, "-af", FILTRO, "-ar", 32000, "-ac", 1,
             "-c:a", "pcm_s16le", "-map_metadata", "-1", "-fflags", "+bitexact", destino)


def main():
    frases = json.loads((AQUI / "frases.json").read_text(encoding="utf-8"))
    insultos = frases.pop("insultos")
    args = sys.argv[1:]
    crudos = SALIDA / "crudos"
    if args == ["--filtro"]:
        lista = sorted(crudos.glob("*.wav"))
        for c in lista:
            filtrar(c, SALIDA / c.name)
        print(f"Listo: {len(lista)} audios rehechos.")
        return
    todo = "--todo" in args
    claves = [a for a in args if a != "--todo"]
    for c in claves:
        if c not in frases:
            sys.exit(f"'{c}' no está en frases.json")
    pendientes = [(c, n, f) for c in claves or frases for n, f in enumerate(frases[c], 1)
                  if todo or claves or not (SALIDA / f"{c}_{n}.wav").exists()]
    if not pendientes:
        print("No falta ninguno.")
        return

    crudos.mkdir(parents=True, exist_ok=True)
    modelo = load_model(str(VOCES / "chatterbox"))
    ref = mx.array(sf.read(AQUI / "referencia.wav", dtype="float32")[0])
    dudosos = []
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        for i, (clave, n, frase) in enumerate(pendientes, 1):
            texto = texto_completo(clave, frase, insultos)
            mejor = None
            for intento in range(INTENTOS):
                mx.random.seed(7 + intento)
                audio = np.concatenate([np.array(r.audio).reshape(-1) for r in modelo.generate(
                    texto, ref_audio=ref, lang_code="es", exaggeration=EMOCION, cfg_weight=CFG, verbose=False)])
                wav = tmp / f"{intento}.wav"
                crudo = tmp / f"crudo{intento}.wav"
                sf.write(crudo, audio, modelo.sample_rate)
                filtrar(crudo, wav)
                ejecutar("ffmpeg", "-loglevel", "error", "-y", "-i", wav, "-ar", 16000, tmp / "16k.wav")
                oido = " ".join(ejecutar("whisper-cli", "-m", VOCES / "ggml-small.bin", "-l", "es",
                                         "-nt", "-np", "-f", tmp / "16k.wav").split())
                nota, bien = evaluar(clave, texto, oido)
                if mejor is None or nota > mejor[0]:
                    mejor = (nota, bien, wav, oido, crudo)
                if bien:
                    break
            _, bien, wav, oido, crudo = mejor
            nombre = f"{clave}_{n}.wav"
            (SALIDA / nombre).write_bytes(wav.read_bytes())
            (crudos / nombre).write_bytes(crudo.read_bytes())
            seg = sf.info(str(wav)).duration
            print(f"[{i}/{len(pendientes)}] {nombre} {seg:.1f} s, {intento + 1} intento(s)"
                  f"{'' if bien else '  <-- REVISAR'}: {oido}", flush=True)
            if not bien:
                dudosos.append(nombre)
    print(f"Listo: {len(pendientes)} audios. Para revisar: {', '.join(dudosos) or 'ninguno'}")


if __name__ == "__main__":
    main()
