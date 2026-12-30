#!/bin/bash
# Genera los audios del animador. La primera vez instala mlx-audio en .venv y descarga
# los modelos a voces/ (3,7 GB); después funciona sin Internet.
# Requiere Mac con Apple Silicon, uv, ffmpeg y whisper-cli (brew install whisper-cpp).
set -e
cd "$(dirname "$0")"
HF=https://huggingface.co

if ! .venv/bin/python -c "import mlx_audio, soundfile" 2>/dev/null; then
	uv venv -q --clear --python 3.12 .venv
	uv pip install -q --python .venv/bin/python --prerelease=allow mlx-audio==0.6.13 soundfile
fi

bajar() {	# destino url (retoma si se corta)
	[ -f "voces/$1" ] && return
	mkdir -p "$(dirname "voces/$1")"
	curl -fL -C - --retry 20 --retry-all-errors --speed-limit 5000 --speed-time 20 -o "voces/$1.tmp" "$2"
	mv "voces/$1.tmp" "voces/$1"
}
for f in config.json tokenizer.json Cangjie5_TC.json model.safetensors; do
	bajar chatterbox/$f $HF/mlx-community/chatterbox-multilingual-v3/resolve/03565773edd72e949572557597af8063bb49a18a/$f
done
for f in config.json model.safetensors; do
	bajar S3TokenizerV2/$f $HF/mlx-community/S3TokenizerV2/resolve/e0c9886f0e1c35ae85b1f27277416fb19fc72bec/$f
done
bajar ggml-small.bin $HF/ggerganov/whisper.cpp/resolve/main/ggml-small.bin

export HF_HUB_OFFLINE=1
exec .venv/bin/python generar.py "$@"
