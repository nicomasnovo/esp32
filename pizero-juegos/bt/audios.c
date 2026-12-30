#include "audios.h"
#include <stdint.h>
#include <string.h>

static const uint8_t *s_pBase;
static uint32_t s_nBloque, s_nPorBloque;

static const uint8_t *s_p;		// bloque actual
static uint32_t s_nQuedan, s_nPos;	// muestras que faltan; posición dentro del bloque
static int s_nDespues = -1;
static int s_Pred, s_Indice;

static const uint16_t Paso[89] = {
	7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
	107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
	876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871,
	5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623,
	27086, 29794, 32767};
static const int8_t Cambio[8] = {-1, -1, -1, -1, 2, 4, 6, 8};

static uint32_t Leer32 (const uint8_t *p)
{
	return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t) p[3] << 24;
}

int AudiosAbrir (const void *pDatos)
{
	const uint8_t *p = pDatos;
	s_pBase = 0;
	s_nQuedan = 0;
	if (memcmp (p, "VOZ1", 4) != 0 || Leer32 (p + 4) != AUDIO_TOTAL) return 0;
	s_nBloque = Leer32 (p + 8);
	s_nPorBloque = Leer32 (p + 12);
	if (s_nBloque < 8 || s_nPorBloque != (s_nBloque - 4) * 2 + 1) return 0;
	s_pBase = p;
	return 1;
}

void AudiosElegir (unsigned nAudio, int nDespues)
{
	if (!s_pBase || nAudio >= AUDIO_TOTAL) return;
	s_p = s_pBase + Leer32 (s_pBase + 16 + 8 * nAudio);
	s_nQuedan = Leer32 (s_pBase + 20 + 8 * nAudio);
	s_nPos = 0;
	s_nDespues = nDespues;
}

unsigned AudiosLeer (short *p, unsigned n)
{
	unsigned k = 0;
	while (k < n)
	{
		if (s_nQuedan == 0)
		{
			if (s_nDespues < 0) break;
			AudiosElegir (s_nDespues, -1);
			if (s_nQuedan == 0) break;
		}
		if (s_nPos == 0)			// cada bloque empieza con una muestra entera
		{
			s_Pred = (int16_t) (s_p[0] | s_p[1] << 8);
			s_Indice = s_p[2] > 88 ? 88 : s_p[2];
		}
		else
		{
			unsigned i = s_nPos - 1;
			unsigned c = s_p[4 + i / 2] >> (i & 1 ? 4 : 0) & 15;
			int paso = Paso[s_Indice], d = paso >> 3;
			if (c & 4) d += paso;
			if (c & 2) d += paso >> 1;
			if (c & 1) d += paso >> 2;
			s_Pred += c & 8 ? -d : d;
			if (s_Pred > 32767) s_Pred = 32767;
			if (s_Pred < -32768) s_Pred = -32768;
			s_Indice += Cambio[c & 7];
			if (s_Indice < 0) s_Indice = 0;
			if (s_Indice > 88) s_Indice = 88;
		}
		p[k++] = s_Pred;
		s_nQuedan--;
		if (++s_nPos == s_nPorBloque) { s_nPos = 0; s_p += s_nBloque; }
	}
	return k;
}
