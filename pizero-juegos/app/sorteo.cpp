//
// Sorteo: un número al azar del 1 al N (N de 2 a 99), sin repetir hasta reiniciar.
// Sirve para rifas, turnos, quién empieza, etc.
//
#include "games.h"
#include <circle/util.h>

#define MAX_N		99

static unsigned s_N = 10;
static boolean s_Drawn[MAX_N + 1];
static unsigned s_Order[MAX_N];		// en el orden en que salieron
static unsigned s_Count = 0;

static TConfirm s_Reset = {316, 248, 156, 64, "REINICIAR", FALSE, 0};

#define ADJ_Y		58
#define ADJ_H		50
#define BOX_X		8
#define BOX_Y		118
#define BOX_W		200
#define BOX_H		120
#define LIST_X		224
#define DRAW_X		8
#define DRAW_Y		248
#define DRAW_W		300
#define DRAW_H		64

static const int s_AdjX[4] = {8, 86, 322, 400};
static const int s_AdjV[4] = {-10, -1, 1, 10};
static const char *s_AdjName[4] = {"-10", "-1", "+1", "+10"};

static void Num (char *s, unsigned v)
{
	char t[12];
	int n = 0;
	do { t[n++] = '0' + v % 10; v /= 10; } while (v);
	while (n) *s++ = t[--n];
	*s = 0;
}

static void DrawN (CLcd *p)
{
	char s[8];
	Num (s, s_N);
	p->Fill (s_AdjX[1] + 72, ADJ_Y - 4, s_AdjX[2] - s_AdjX[1] - 72, ADJ_H + 8, RED);
	p->TextC (LCD_W / 2, ADJ_Y + 1, s, 3, WHITE, RED);
}

static void DrawBox (CLcd *p, unsigned n, u16 color)
{
	char s[8] = "?";
	if (n) Num (s, n);
	p->Button (BOX_X, BOX_Y, BOX_W, BOX_H, s, 6, WHITE, color);
}

static void DrawList (CLcd *p)
{
	p->Fill (LIST_X, BOX_Y, LCD_W - LIST_X, BOX_H, RED);
	char s[24], n[8];
	strcpy (s, "SALIERON ");
	Num (n, s_Count);
	strcat (s, n);
	strcat (s, " DE ");
	Num (n, s_N);
	strcat (s, n);
	p->Text (LIST_X, BOX_Y, s, 1, DIM, RED);

	// los últimos 8, el más nuevo primero
	for (unsigned k = 0; k < 8 && k < s_Count; k++)
	{
		Num (n, s_Order[s_Count - 1 - k]);
		p->Text (LIST_X + (k % 4) * 62, BOX_Y + 24 + (k / 4) * 44, n, 2, k == 0 ? WHITE : DIM, RED);
	}
}

static void DrawAll (CLcd *p)
{
	p->Fill (0, 0, LCD_W, LCD_H, RED);
	MenuButton (p);
	p->Text (114, 20, "SORTEO", 2, SUN, RED);
	p->Text (228, 24, "NUMEROS DEL 1 AL:", 1, DIM, RED);
	for (int i = 0; i < 4; i++)
	{
		p->Button (s_AdjX[i], ADJ_Y, 72, ADJ_H, s_AdjName[i], 2, DEEP, WHITE);
	}
	DrawN (p);
	DrawBox (p, s_Count ? s_Order[s_Count - 1] : 0, INK);
	DrawList (p);
	p->Button (DRAW_X, DRAW_Y, DRAW_W, DRAW_H, "SORTEAR", 3, SUN, INK);
	s_Reset.bAsking = FALSE;
	s_Reset.Draw (p);
}

static void Clear (void)
{
	memset (s_Drawn, 0, sizeof s_Drawn);
	s_Count = 0;
}

static void Draw (TApp &app)
{
	CLcd *p = app.pLcd;
	if (s_Count >= s_N)
	{
		p->Button (DRAW_X, DRAW_Y, DRAW_W, DRAW_H, "NO QUEDAN", 3, DEEP, WHITE);
		CTimer::SimpleMsDelay (1200);
		p->Button (DRAW_X, DRAW_Y, DRAW_W, DRAW_H, "SORTEAR", 3, SUN, INK);
		return;
	}

	// elegir entre los que quedan
	unsigned k = app.pRandom->GetNumber () % (s_N - s_Count);
	unsigned n = 0;
	for (unsigned i = 1; i <= s_N; i++)
	{
		if (!s_Drawn[i] && k-- == 0) { n = i; break; }
	}

	// unos 1,5 s de números al azar que se van frenando
	for (unsigned f = 0; f < 14; f++)
	{
		DrawBox (p, 1 + app.pRandom->GetNumber () % s_N, RED);
		CTimer::SimpleMsDelay (40 + f * 12);
	}

	s_Drawn[n] = TRUE;
	s_Order[s_Count++] = n;
	DrawBox (p, n, INK);
	DrawList (p);
}

void Sorteo (TApp &app)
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
			Clear ();
			DrawBox (p, 0, INK);
			DrawList (p);
			continue;
		}

		boolean bAdj = FALSE;
		for (int i = 0; i < 4; i++)
		{
			if (In (ev, s_AdjX[i], ADJ_Y, 72, ADJ_H, 3))
			{
				int v = (int) s_N + s_AdjV[i];
				if (v < 2) v = 2;
				if (v > MAX_N) v = MAX_N;
				s_N = v;
				Clear ();		// cambiar el rango empieza de nuevo
				DrawN (p);
				DrawBox (p, 0, INK);
				DrawList (p);
				bAdj = TRUE;
			}
		}
		if (bAdj)
		{
			continue;
		}

		if (In (ev, DRAW_X, DRAW_Y, DRAW_W, DRAW_H, 6) || In (ev, BOX_X, BOX_Y, BOX_W, BOX_H, 6))
		{
			Draw (app);
			app.pTouch->Flush ();
		}
	}
}
