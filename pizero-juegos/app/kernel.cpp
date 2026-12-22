//
// Juegos para Raspberry Pi Zero W, sin sistema operativo (Circle).
// Pantalla 3.5" ILI9486 + táctil XPT2046.
//
//   Inicio: 3 categorías
//     JUEGOS:     Bingo, Gato, Mayor o menor
//     TIEMPO:     Cronómetro, Cuenta regresiva
//     UTILIDADES: Dados, Contadores (anotador), Sorteo
//   En cualquier juego: botón MENU o mantener apretado 5 s -> vuelve a su categoría
//   En una categoría: VOLVER o mantener 5 s -> inicio
//   En el inicio: AJUSTAR TOQUE o mantener 5 s -> ajustar el táctil (tocar 3 cruces)
//
#include "kernel.h"
#include "games.h"
#include <circle/timer.h>
#include <circle/util.h>

struct TItem { const char *pName; void (*pRun) (TApp &); };
struct TCategory { const char *pName; const char *pDesc; unsigned nItems; TItem Items[3]; };

static const TCategory s_Cat[3] = {
	{"JUEGOS", "BINGO, GATO, MAYOR O MENOR", 3,
		{{"BINGO", Bingo}, {"GATO", Gato}, {"MAYOR O MENOR", Mayor}}},
	{"TIEMPO", "CRONOMETRO, CUENTA REGRESIVA", 2,
		{{"CRONOMETRO", Crono}, {"CUENTA REGRESIVA", Reloj}}},
	{"UTILIDADES", "DADOS, CONTADORES, SORTEO", 3,
		{{"DADOS", Dados}, {"CONTADORES", Cartas}, {"SORTEO", Sorteo}}},
};

// filas grandes, iguales en el inicio y en cada categoría
#define ROW_X	8
#define ROW_W	464
#define ROW_H	82
static const int s_RowY[3] = {54, 142, 230};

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
		int y = s_RowY[i];
		m_Lcd.Fill (ROW_X, y, ROW_W, ROW_H, SUN);
		m_Lcd.Text (ROW_X + 16, y + 10, s_Cat[i].pName, 3, INK, SUN);
		m_Lcd.Text (ROW_X + 16, y + 62, s_Cat[i].pDesc, 1, DEEP, SUN);
	}
}

void CKernel::DrawCategory (unsigned c)
{
	m_Lcd.Fill (0, 0, LCD_W, LCD_H, RED);
	m_Lcd.Button (BACK_X, BACK_Y, BACK_W, BACK_H, "VOLVER", 2, DEEP, WHITE);
	m_Lcd.Text (BACK_X + BACK_W + 16, 20, s_Cat[c].pName, 2, SUN, RED);
	for (unsigned i = 0; i < s_Cat[c].nItems; i++)
	{
		m_Lcd.Button (ROW_X, s_RowY[i], ROW_W, ROW_H, s_Cat[c].Items[i].pName, 3, SUN, INK);
	}
}

// fila tocada (0..n-1) o -1
static int RowAt (const TTouchEvent &ev, unsigned n)
{
	for (unsigned i = 0; i < n; i++)
	{
		if (In (ev, ROW_X, s_RowY[i], ROW_W, ROW_H, 3)) return i;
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
