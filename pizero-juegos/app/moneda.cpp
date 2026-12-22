//
// Moneda: cara o sello. La moneda gira en el aire (se agranda al subir y se achica al caer)
// y se va frenando; cada lanzamiento tarda distinto, entre 2 y 5 segundos.
//
#include "games.h"
#include <circle/util.h>

#define FLIP_MIN_US	2000000
#define FLIP_MAX_US	5000000

enum { NONE, CARA, SELLO };

static unsigned s_Count[3] = {0, 0, 0};		// [CARA], [SELLO]
static int s_Last = NONE;

static TConfirm s_Reset = {300, 8, 172, 40, "REINICIAR", FALSE, 0};

#define CX		240		// centro de la moneda
#define CY		152
#define R0		80		// radio en la mesa
#define RMAX		100		// radio en lo más alto
#define BOX_X		(CX - RMAX)
#define BOX_Y		(CY - RMAX)
#define BOX_S		(2 * RMAX)
#define RIM		6		// borde
#define FLIP_X		8
#define FLIP_Y		262
#define FLIP_W		464
#define FLIP_H		50

static const u16 GOLD = RGB (0xff, 0xc7, 0x2c), GOLD_RIM = RGB (0xb8, 0x7a, 0x0a);
static const u16 SILVER = RGB (0xf2, 0xf2, 0xf2), SILVER_RIM = RGB (0x9a, 0x9a, 0xa4);

static const float PI = 3.14159265f;

// seno aproximado (Bhaskara), sin usar la librería matemática
static float Sin (float x)
{
	float t = x / (2 * PI);
	x -= 2 * PI * (float) (int) t;
	if (x < 0) x += 2 * PI;
	float s = 1;
	if (x > PI) { x -= PI; s = -1; }
	float a = x * (PI - x);
	return s * 16 * a / (5 * PI * PI - 4 * a);
}

static int ISqrt (int v)
{
	if (v <= 0) return 0;
	int r = 0, b = 1 << 14;
	while (b > v) b >>= 2;
	while (b)
	{
		if (v >= r + b) { v -= r + b; r = (r >> 1) + b; }
		else r >>= 1;
		b >>= 2;
	}
	return r;
}

// Moneda de radio r, vista de costado según cs (1 = de frente, 0 = de canto, negativo = el otro lado)
static void DrawCoin (CLcd *p, int r, float cs)
{
	boolean bCara = cs >= 0;
	if (cs < 0) cs = -cs;
	int rx = (int) (r * cs);
	if (rx < 3) rx = 3;
	u16 face = bCara ? GOLD : SILVER, rim = bCara ? GOLD_RIM : SILVER_RIM;

	int irx = rx - RIM, iry = r - RIM;
	for (int dy = -RMAX; dy < RMAX; dy++)
	{
		int hw = -1, ihw = -1;
		if (dy > -r && dy < r)
		{
			hw = rx * ISqrt (r * r - dy * dy) / r;
		}
		if (irx > 0 && dy > -iry && dy < iry)
		{
			ihw = irx * ISqrt (iry * iry - dy * dy) / iry;
		}
		p->Row (BOX_X, CY + dy, BOX_S, RMAX - hw, RMAX + hw + 1, rim, RMAX - ihw, RMAX + ihw + 1, face, RED);
	}
}

static void DrawFace (CLcd *p)
{
	DrawCoin (p, R0, s_Last == SELLO ? -1.0f : 1.0f);
	const char *pText = s_Last == CARA ? "CARA" : s_Last == SELLO ? "SELLO" : "?";
	u16 face = s_Last == SELLO ? SILVER : GOLD;
	p->TextC (CX, CY - (s_Last == NONE ? 40 : 24), pText, s_Last == NONE ? 5 : 3, INK, face);
}

static void Num (char *s, unsigned v)
{
	char t[12];
	int n = 0;
	do { t[n++] = '0' + v % 10; v /= 10; } while (v);
	while (n) *s++ = t[--n];
	*s = 0;
}

static void DrawCounts (CLcd *p)
{
	char s[8];
	p->Fill (0, 96, BOX_X - 4, 120, RED);
	p->Fill (BOX_X + BOX_S + 4, 96, LCD_W - BOX_X - BOX_S - 4, 120, RED);
	p->TextC (BOX_X / 2, 100, "CARA", 2, s_Last == CARA ? SUN : DIM, RED);
	Num (s, s_Count[CARA]);
	p->TextC (BOX_X / 2, 140, s, 4, s_Last == CARA ? WHITE : DIM, RED);
	int rx = (BOX_X + BOX_S + LCD_W) / 2;
	p->TextC (rx, 100, "SELLO", 2, s_Last == SELLO ? SUN : DIM, RED);
	Num (s, s_Count[SELLO]);
	p->TextC (rx, 140, s, 4, s_Last == SELLO ? WHITE : DIM, RED);
}

static void DrawAll (CLcd *p)
{
	p->Fill (0, 0, LCD_W, LCD_H, RED);
	MenuButton (p);
	p->Text (114, 20, "MONEDA", 2, SUN, RED);
	s_Reset.bAsking = FALSE;
	s_Reset.Draw (p);
	DrawFace (p);
	DrawCounts (p);
	p->Button (FLIP_X, FLIP_Y, FLIP_W, FLIP_H, "LANZAR", 3, SUN, INK);
}

static void Flip (TApp &app)
{
	CLcd *p = app.pLcd;
	unsigned nTotal = FLIP_MIN_US + app.pRandom->GetNumber () % (FLIP_MAX_US - FLIP_MIN_US + 1);
	int result = app.pRandom->GetNumber () % 2 ? CARA : SELLO;

	// medias vueltas: más tiempo en el aire, más vueltas; par termina en cara, impar en sello
	int k = (int) (nTotal / 220000);
	if ((k % 2 == 0) != (result == CARA)) k++;
	float fEnd = k * PI;

	p->Button (FLIP_X, FLIP_Y, FLIP_W, FLIP_H, "...", 3, DEEP, WHITE);
	unsigned t0 = CTimer::GetClockTicks ();
	while (1)
	{
		unsigned el = CTimer::GetClockTicks () - t0;
		if (el >= nTotal)
		{
			break;
		}
		float t = (float) el / nTotal;
		float fAngle = fEnd * (2 * t - t * t);			// gira rápido y se va frenando
		int r = R0 + (int) ((RMAX - R0) * Sin (PI * t));	// sube y baja
		DrawCoin (p, r, Sin (fAngle + PI / 2));
	}

	s_Last = result;
	s_Count[result]++;
	DrawFace (p);
	DrawCounts (p);
	p->Button (FLIP_X, FLIP_Y, FLIP_W, FLIP_H, "LANZAR", 3, SUN, INK);
}

void Moneda (TApp &app)
{
	CLcd *p = app.pLcd;
	DrawAll (p);

	while (1)
	{
		TTouchEvent ev = app.pTouch->Poll ();
		s_Reset.Update (p);
		if (ev.Type == TouchHold)
		{
			return;
		}
		if (ev.Type != TouchTap)
		{
			continue;
		}
		if (InMenu (ev))
		{
			return;
		}
		if (s_Reset.Tap (p, ev))
		{
			s_Count[CARA] = s_Count[SELLO] = 0;
			s_Last = NONE;
			DrawFace (p);
			DrawCounts (p);
			continue;
		}

		if (In (ev, FLIP_X, FLIP_Y, FLIP_W, FLIP_H, 6) || In (ev, BOX_X, BOX_Y, BOX_S, BOX_S, 0))
		{
			Flip (app);
			app.pTouch->Flush ();
		}
	}
}
