//
// Prueba: se conecta al parlante "5775" y repite el 22, mostrando cada paso en la pantalla.
//   Arriba: pasos. Al medio: números para diagnóstico. Abajo: mensajes internos de BTstack.
//
#include <circle/actled.h>
#include <circle/spimaster.h>
#include <circle/startup.h>
#include <circle/timer.h>
#include <circle/util.h>
#include "lcd.h"
#include "parlante.h"

extern "C" int snprintf (char *d, size_t n, const char *f, ...);
extern "C" const short clip[], clip_fin[];

#define COLS	60
#define PASOS	13		// líneas de pasos
#define Y_PASOS	20
#define Y_DATOS	(Y_PASOS + PASOS * 16 + 4)
#define Y_LOG	(Y_DATOS + 20)
#define LOGS	4

static CLcd *s_pLcd;
static char s_Paso[PASOS][COLS + 1];
static unsigned s_nPasos;

static void Linea (int y, const char *s, u16 fg, u16 bg)
{
	char t[COLS + 1];
	unsigned i = 0;
	for (; i < COLS && s[i] && s[i] != '\n'; i++) t[i] = s[i] >= ' ' && s[i] < 127 ? s[i] : '?';
	for (; i < COLS; i++) t[i] = ' ';
	t[COLS] = 0;
	s_pLcd->Text (0, y, t, 1, fg, bg);
}

static void Paso (const char *s)
{
	if (s_nPasos == PASOS)
	{
		for (unsigned i = 1; i < PASOS; i++)
		{
			memcpy (s_Paso[i - 1], s_Paso[i], COLS + 1);
			Linea (Y_PASOS + (i - 1) * 16, s_Paso[i - 1], WHITE, DEEP);
		}
		s_nPasos--;
	}
	strncpy (s_Paso[s_nPasos], s, COLS);
	s_Paso[s_nPasos][COLS] = 0;
	Linea (Y_PASOS + s_nPasos * 16, s_Paso[s_nPasos], WHITE, DEEP);
	s_nPasos++;
}

static unsigned s_nPos;
static unsigned Leer (short *p, unsigned n)
{
	unsigned k = 0;
	while (k < n && clip + s_nPos < clip_fin) p[k++] = clip[s_nPos++];
	return k;
}

int main (void)
{
	CActLED Led;
	CSPIMaster SPI (LCD_SPI_CLOCK, 0, 0);
	SPI.Initialize ();
	CLcd Lcd (&SPI);
	s_pLcd = &Lcd;
	Lcd.Init ();
	Lcd.Fill (0, 0, LCD_W, LCD_H, DEEP);
	Linea (0, " PRUEBA BLUETOOTH - PARLANTE 5775", INK, SUN);

	ParlanteInit ("5775", Paso);

	unsigned nVeces = 0, nTurno = 0;
	unsigned tFin = CTimer::GetClockTicks (), tDatos = tFin;
	bool bSonaba = false;
	while (1)
	{
		ParlantePoll ();
		unsigned t = CTimer::GetClockTicks ();

		bool bSuena = ParlanteSonando ();
		if (bSuena || !ParlanteConectado ()) tFin = t;
		if (bSonaba && !bSuena) Paso ("   TERMINO");
		bSonaba = bSuena;
		if (ParlanteConectado () && !bSuena && t - tFin > 3000000)
		{
			char s[COLS + 1];
			snprintf (s, sizeof s, "10. DICIENDO EL 22 (VEZ %u)", ++nVeces);
			Paso (s);
			s_nPos = 0;
			ParlanteTocar (Leer);
			bSonaba = true;
		}

		if (t - tDatos > 200000)	// una línea por vez, para no demorar el audio
		{
			tDatos = t;
			if (nTurno == 0)
			{
				TParlanteEstado e;
				ParlanteEstado (&e);
				char s[COLS + 1];
				snprintf (s, sizeof s, "TX %u RX %u ERR %u CTS %d AUDIO %u ATRASO %u",
					  e.nEnviados, e.nRecibidos, e.nErrores, e.bCTS, e.nPaquetes, e.nAtraso);
				Linea (Y_DATOS, s, INK, SUN);
				static bool b;
				b = !b;
				if (b) Led.On (); else Led.Off ();
			}
			else
			{
				const char *p = ParlanteLog (LOGS - nTurno);
				Linea (Y_LOG + (nTurno - 1) * 16, p ? p : "", DIM, INK);
			}
			nTurno = (nTurno + 1) % (LOGS + 1);
		}
	}
	return EXIT_HALT;
}
