//
// Bingo 90: tocar para sacar un número (con ruleta de 3 a 10 s), sin repetir.
//
#include "games.h"
#include "voz.h"
#include <circle/util.h>

#define BALL_X	125
#define BALL_Y	172
#define BALL_R	106
#define BALL_IN	84

#define GRID_X	262
#define GRID_Y	46
#define CELL_W	21
#define CELL_H	30

#define SPIN_MIN_US	3000000		// ruleta: entre 3
#define SPIN_MAX_US	10000000	// y 10 segundos

// la partida se mantiene al ir al menú y volver
static boolean s_Drawn[91];
static unsigned s_Count = 0, s_Last = 0;

static TConfirm s_New = {8, 282, 120, 34, "NUEVO", FALSE, 0};

// Número grande dentro de la bola, siempre en una caja de 2 dígitos
static void BallNumber (CLcd *p, unsigned n, u16 color)
{
	const unsigned scale = 7;
	int cw = p->TextW ("0", scale);
	int th = p->TextH (scale);
	int x = BALL_X - cw, y = BALL_Y - th / 2;

	char s[3] = {(char) ('0' + n / 10), (char) ('0' + n % 10), 0};
	if (n < 10)
	{
		s[0] = s[1];
		s[1] = 0;
		p->Fill (x, y, cw / 2, th, WHITE);
		p->Fill (x + cw + cw / 2, y, cw / 2, th, WHITE);
		x += cw / 2;
	}
	p->Text (x, y, s, scale, color, WHITE);
}

static void DrawBall (CLcd *p)
{
	p->Circle (BALL_X, BALL_Y, BALL_R, SUN);
	p->Circle (BALL_X, BALL_Y, BALL_IN, WHITE);
	if (s_Last)
	{
		BallNumber (p, s_Last, INK);
	}
	else
	{
		p->TextC (BALL_X, BALL_Y - p->TextH (6) / 2, "?", 6, DIM, WHITE);
	}
}

static void DrawCell (CLcd *p, unsigned n)
{
	unsigned i = n - 1;
	int x = GRID_X + (i % 10) * CELL_W;
	int y = GRID_Y + (i / 10) * CELL_H;

	u16 bg = n == s_Last ? SUN : s_Drawn[n] ? WHITE : DEEP;
	u16 fg = s_Drawn[n] ? INK : DIM;
	p->Fill (x + 1, y + 1, CELL_W - 2, CELL_H - 2, bg);

	char s[3] = {(char) (n >= 10 ? '0' + n / 10 : '0' + n), (char) (n >= 10 ? '0' + n % 10 : 0), 0};
	p->TextC (x + CELL_W / 2, y + (CELL_H - (int) p->TextH (1)) / 2, s, 1, fg, bg);
}

static void DrawCount (CLcd *p)
{
	char s[16];
	strcpy (s, "SALIERON   ");
	s[9] = s_Count >= 10 ? '0' + s_Count / 10 : ' ';
	s[10] = '0' + s_Count % 10;
	p->Text (GRID_X, 12, s, 2, WHITE, RED);
}

static void DrawAll (CLcd *p)
{
	p->Fill (0, 0, LCD_W, LCD_H, RED);
	MenuButton (p);
	p->Text (112, 10, "BINGO", 3, SUN, RED);
	DrawBall (p);
	DrawCount (p);
	for (unsigned n = 1; n <= 90; n++)
	{
		DrawCell (p, n);
	}
	s_New.bAsking = FALSE;
	s_New.Draw (p);
	p->Text (138, 291, "TOCA: SACAR", 1, WHITE, RED);
}

// Ruleta: números al azar que se van frenando
static void Spin (TApp &app)
{
	CLcd *p = app.pLcd;
	unsigned nTotal = SPIN_MIN_US + app.pRandom->GetNumber () % (SPIN_MAX_US - SPIN_MIN_US + 1);
	unsigned t0 = CTimer::GetClockTicks ();
	unsigned shown = 0;

	while (1)
	{
		unsigned nElapsed = CTimer::GetClockTicks () - t0;
		if (nElapsed >= nTotal)
		{
			break;
		}

		unsigned n;
		do
		{
			n = 1 + app.pRandom->GetNumber () % 90;
		}
		while (n == shown);
		shown = n;
		BallNumber (p, n, RED);

		// de 40 ms al principio a ~450 ms al final
		unsigned pc = nElapsed / (nTotal / 100 + 1);		// 0..100
		CTimer::SimpleMsDelay (40 + 410 * pc * pc / 10000);
	}
}

static void DrawNumber (TApp &app)
{
	CLcd *p = app.pLcd;
	if (s_Count == 90)
	{
		return;
	}

	unsigned k = app.pRandom->GetNumber () % (90 - s_Count);
	unsigned n = 0;
	for (unsigned i = 1; i <= 90; i++)
	{
		if (!s_Drawn[i] && k-- == 0)
		{
			n = i;
			break;
		}
	}

	VozCallar ();
	Spin (app);

	unsigned prev = s_Last;
	s_Drawn[n] = TRUE;
	s_Count++;
	s_Last = n;

	BallNumber (p, n, INK);
	if (prev)
	{
		DrawCell (p, prev);
	}
	DrawCell (p, n);
	DrawCount (p);
	VozNumero (n, s_Count == 90);
}

void Bingo (TApp &app)
{
	CLcd *p = app.pLcd;
	if (!VozPregunta (app))		// con voz o sin voz
	{
		return;
	}
	DrawAll (p);
	app.pTouch->Flush ();
	if (s_Count == 0)
	{
		VozInicio ();
	}

	while (1)
	{
		TTouchEvent ev = app.pTouch->Poll ();
		s_New.Update (p);

		if (ev.Type == TouchHold)
		{
			VozCallar ();
			return;
		}
		if (ev.Type != TouchTap)
		{
			continue;
		}
		if (InMenu (ev))
		{
			VozCallar ();
			return;
		}
		if (In (ev, s_New.x, s_New.y, s_New.w, s_New.h, 4) || s_New.bAsking)
		{
			// tocar NUEVO dos veces borra; tocar en otro lado cancela sin sacar número
			if (s_New.Tap (p, ev))
			{
				memset (s_Drawn, 0, sizeof s_Drawn);
				s_Count = 0;
				s_Last = 0;
				DrawAll (p);
				VozInicio ();
			}
			continue;
		}

		DrawNumber (app);
		app.pTouch->Flush ();	// lo que se tocó durante la ruleta no cuenta
	}
}
