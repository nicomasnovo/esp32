//
// Juegos para Raspberry Pi Zero W, sin sistema operativo (Circle).
// Pantalla 3.5" ILI9486 + táctil XPT2046.
//
//   Inicio: 3 categorías
//     JUEGOS:     Bingo, Gato, Mayor o menor
//     TIEMPO:     Cronómetro, Cuenta regresiva
//     UTILIDADES: Dados, Moneda, Contadores (anotador), Sorteo
//   En cualquier juego: botón MENU o mantener apretado 5 s -> vuelve a su categoría
//   En una categoría: VOLVER o mantener 5 s -> inicio
//   En el inicio: AJUSTAR TOQUE o mantener 5 s -> ajustar el táctil (tocar 3 cruces)
//
#include "kernel.h"
#include "games.h"
#include "icons.h"
#include <circle/timer.h>
#include <circle/util.h>

struct TItem { const char *pName; void (*pRun) (TApp &); TIcon Icon; };
struct TCategory { const char *pName; const char *pDesc; TIcon Icon; unsigned nItems; TItem Items[4]; };

static const TCategory s_Cat[3] = {
	{"JUEGOS", "BINGO, GATO, MAYOR O MENOR", IconDie, 3,
		{{"BINGO", Bingo, IconBall}, {"GATO", Gato, IconGrid}, {"MAYOR O MENOR", Mayor, IconCards}}},
	{"TIEMPO", "CRONOMETRO, CUENTA REGRESIVA", IconClock, 2,
		{{"CRONOMETRO", Crono, IconStopwatch}, {"CUENTA REGRESIVA", Reloj, IconHourglass}}},
	{"UTILIDADES", "DADOS, MONEDA, CONTADORES, SORTEO", IconCalc, 4,
		{{"DADOS", Dados, IconDie}, {"MONEDA", Moneda, IconCoin}, {"CONTADORES", Cartas, IconPlus}, {"SORTEO", Sorteo, IconTicket}}},
};

// filas grandes: 3 de 82 px (inicio y categorías de hasta 3), o 4 de 62 px
#define ROW_X	8
#define ROW_W	464
#define ROW_TOP	54
#define ICON_CX	52		// centro de los íconos, a la izquierda de cada fila
#define TEXT_X	96		// el texto empieza después del ícono

static int RowH (unsigned n)
{
	return n <= 3 ? 82 : 62;
}

static int RowY (unsigned i, unsigned n)
{
	return ROW_TOP + i * (RowH (n) + (n <= 3 ? 6 : 4));
}

#define CAL_X	300		// AJUSTAR TOQUE, arriba a la derecha del inicio
#define CAL_Y	8
#define CAL_W	172
#define CAL_H	38
#define BACK_X	8		// VOLVER, arriba a la izquierda de cada categoría
#define BACK_Y	8
#define BACK_W	112
#define BACK_H	40

CKernel::CKernel (void)
:	m_SPI (LCD_SPI_CLOCK, 0, 0),
	m_Lcd (&m_SPI),
	m_Touch (&m_SPI)
{
}

boolean CKernel::Initialize (void)
{
	return m_SPI.Initialize ();
}

void CKernel::DrawHome (void)
{
	m_Lcd.Fill (0, 0, LCD_W, LCD_H, RED);
	m_Lcd.Text (16, 14, "INICIO", 2, SUN, RED);
	m_Lcd.Button (CAL_X, CAL_Y, CAL_W, CAL_H, "AJUSTAR TOQUE", 1, DEEP, WHITE);
	for (unsigned i = 0; i < 3; i++)
	{
		int y = RowY (i, 3);
		m_Lcd.Fill (ROW_X, y, ROW_W, RowH (3), SUN);
		DrawIcon (&m_Lcd, s_Cat[i].Icon, ICON_CX, y + RowH (3) / 2, 62, SUN);
		m_Lcd.Text (TEXT_X, y + 10, s_Cat[i].pName, 3, INK, SUN);
		m_Lcd.Text (TEXT_X, y + 62, s_Cat[i].pDesc, 1, DEEP, SUN);
	}
}

void CKernel::DrawCategory (unsigned c)
{
	m_Lcd.Fill (0, 0, LCD_W, LCD_H, RED);
	m_Lcd.Button (BACK_X, BACK_Y, BACK_W, BACK_H, "VOLVER", 2, DEEP, WHITE);
	m_Lcd.Text (BACK_X + BACK_W + 16, 20, s_Cat[c].pName, 2, SUN, RED);
	for (unsigned i = 0; i < s_Cat[c].nItems; i++)
	{
		unsigned n = s_Cat[c].nItems;
		int y = RowY (i, n), h = RowH (n);
		const char *pName = s_Cat[c].Items[i].pName;
		m_Lcd.Fill (ROW_X, y, ROW_W, h, SUN);
		DrawIcon (&m_Lcd, s_Cat[c].Items[i].Icon, ICON_CX, y + h / 2, h - 18, SUN);
		// el nombre centrado en lo que queda a la derecha del ícono; si no cabe grande, más chico
		unsigned scale = m_Lcd.TextW (pName, 3) <= (unsigned) (ROW_X + ROW_W - TEXT_X - 8) ? 3 : 2;
		m_Lcd.TextC ((TEXT_X + ROW_X + ROW_W) / 2, y + (h - (int) m_Lcd.TextH (scale)) / 2, pName, scale, INK, SUN);
	}
}

// fila tocada (0..n-1) o -1
static int RowAt (const TTouchEvent &ev, unsigned n)
{
	for (unsigned i = 0; i < n; i++)
	{
		if (In (ev, ROW_X, RowY (i, n), ROW_W, RowH (n), 2)) return i;
	}
	return -1;
}

// Una categoría: elegir un juego, jugarlo y volver acá. Sale con VOLVER o mantener.
void CKernel::Category (unsigned c, TApp &app)
{
	while (1)
	{
		DrawCategory (c);
		m_Touch.Flush ();

		int k = -1;
		while (k < 0)
		{
			TTouchEvent ev = m_Touch.Poll ();
			if (ev.Type == TouchHold)
			{
				return;
			}
			if (ev.Type != TouchTap)
			{
				continue;
			}
			if (In (ev, BACK_X, BACK_Y, BACK_W, BACK_H))
			{
				return;
			}
			k = RowAt (ev, s_Cat[c].nItems);
		}

		m_Touch.Flush ();
		s_Cat[c].Items[k].pRun (app);
	}
}

static void Cross (CLcd *p, int x, int y, u16 color)
{
	p->Fill (x - 20, y - 2, 41, 5, color);
	p->Fill (x - 2, y - 20, 5, 41, color);
}

static void Num (char *s, int v)
{
	char t[12];
	int n = 0;
	if (v < 0) { *s++ = '-'; v = -v; }
	do { t[n++] = '0' + v % 10; v /= 10; } while (v);
	while (n) *s++ = t[--n];
	*s = 0;
}

// Tocar 3 cruces: arriba-izquierda, arriba-derecha, abajo-izquierda.
// Con eso se sabe qué canal del chip es cada eje, su sentido y su escala.
void CKernel::Calibrate (void)
{
	static const int px[3] = {40, 440, 40}, py[3] = {40, 40, 280};
	int rx[3], ry[3];

	for (int k = 0; k < 3; k++)
	{
		m_Lcd.Fill (0, 0, LCD_W, LCD_H, RED);
		m_Lcd.TextC (LCD_W / 2, 120, "TOCA EL CENTRO", 2, WHITE, RED);
		m_Lcd.TextC (LCD_W / 2, 146, "DE LA CRUZ", 2, WHITE, RED);
		m_Lcd.TextC (LCD_W / 2, 190, k == 0 ? "1 DE 3" : k == 1 ? "2 DE 3" : "3 DE 3", 2, SUN, RED);
		Cross (&m_Lcd, px[k], py[k], SUN);
		m_Touch.Flush ();

		TTouchEvent ev;
		do
		{
			ev = m_Touch.Poll ();
			if (ev.Type == TouchHold)
			{
				return;		// cancelar sin cambiar nada
			}
		}
		while (ev.Type != TouchTap);
		rx[k] = ev.RawX;
		ry[k] = ev.RawY;
	}

	// de la cruz 1 a la 2 solo cambia la X de pantalla: el canal que más se movió es la X
	int dX = rx[1] - rx[0], dY = ry[1] - ry[0];
	boolean bSwap = (dY < 0 ? -dY : dY) > (dX < 0 ? -dX : dX);
	int aTL = bSwap ? ry[0] : rx[0], aTR = bSwap ? ry[1] : rx[1];
	int bTL = bSwap ? rx[0] : ry[0], bBL = bSwap ? rx[2] : ry[2];

	int a0 = aTL - (aTR - aTL) * px[0] / (px[1] - px[0]);
	int a1 = a0 + (aTR - aTL) * LCD_W / (px[1] - px[0]);
	int b0 = bTL - (bBL - bTL) * py[0] / (py[2] - py[0]);
	int b1 = b0 + (bBL - bTL) * LCD_H / (py[2] - py[0]);

	boolean bOk = (a1 - a0 > 300 || a0 - a1 > 300) && (b1 - b0 > 300 || b0 - b1 > 300);
	if (bOk)
	{
		m_Touch.SetCal (bSwap, a0, a1, b0, b1);
	}

	// pantalla de prueba: cada toque deja una marca; LISTO vuelve al menú
	m_Lcd.Fill (0, 0, LCD_W, LCD_H, RED);
	m_Lcd.TextC (LCD_W / 2, 16, bOk ? "AJUSTADO. TOCA PARA PROBAR" : "NO SALIO, QUEDA EL ANTERIOR", 2, bOk ? WHITE : SUN, RED);

	boolean s;
	int c[4];
	m_Touch.GetCal (&s, &c[0], &c[1], &c[2], &c[3]);
	char line[64], n[12];
	strcpy (line, s ? "CAL 1 " : "CAL 0 ");
	for (int i = 0; i < 4; i++)
	{
		Num (n, c[i]);
		strcat (line, n);
		strcat (line, " ");
	}
	m_Lcd.TextC (LCD_W / 2, 44, line, 1, DIM, RED);
	m_Lcd.Button (170, 256, 140, 52, "LISTO", 3, SUN, INK);
	m_Touch.Flush ();

	while (1)
	{
		TTouchEvent ev = m_Touch.Poll ();
		if (ev.Type == TouchHold)
		{
			return;
		}
		if (ev.Type != TouchTap)
		{
			continue;
		}
		if (In (ev, 170, 256, 140, 52))
		{
			return;
		}
		Cross (&m_Lcd, ev.x, ev.y, WHITE);
	}
}

TShutdownMode CKernel::Run (void)
{
	m_Lcd.Init ();
	m_ActLED.On ();

	TApp app = {&m_Lcd, &m_Touch, &m_Random};

	while (1)
	{
		DrawHome ();
		m_Touch.Flush ();

		int c = -1;
		boolean bCal = FALSE;
		while (c < 0 && !bCal)
		{
			TTouchEvent ev = m_Touch.Poll ();
			if (ev.Type == TouchHold)
			{
				bCal = TRUE;
			}
			else if (ev.Type == TouchTap)
			{
				if (In (ev, CAL_X, CAL_Y, CAL_W, CAL_H, 4)) bCal = TRUE;
				else c = RowAt (ev, 3);
			}
		}

		if (bCal)
		{
			Calibrate ();
		}
		else
		{
			Category (c, app);
		}
		m_Touch.Flush ();
	}

	return ShutdownHalt;
}
