//
// Lee los audios de audios.bin (ver empaquetar.py), que ya está cargado en memoria.
//
#ifndef _audios_h
#define _audios_h

#ifdef __cplusplus
extern "C" {
#endif

#define AUDIO_INICIO	0
			// 1..90: los números
#define AUDIO_FINAL	91
#define AUDIO_TOTAL	92

int AudiosAbrir (const void *pDatos);			// 0 si ahí no están los audios
void AudiosElegir (unsigned nAudio, int nDespues);	// nDespues: el que sigue, o -1
unsigned AudiosLeer (short *p, unsigned n);		// devuelve cuántas muestras quedaban; menos de n = terminó

#ifdef __cplusplus
}
#endif

#endif
