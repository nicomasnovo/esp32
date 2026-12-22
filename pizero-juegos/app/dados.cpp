//
// Dados: elegir el tipo (D4 a D100) y cuántos (1 a 6). Se lanzan todos juntos,
// con una animación corta, y se ve cada resultado y la suma.
//
#include "games.h"
#include <circle/util.h>

#define NTYPE		7
static const unsigned s_Sides[NTYPE] = {4, 6, 8, 10, 12, 20, 100};
static const char *s_TypeName[NTYPE] = {"D4", "D6", "D8", "D10", "D12", "D20", "D100"};
#define MAX_DICE	6

static unsigned s_Type = 1;			// D6
static unsigned s_Count = 2;
static unsigned s_Value[MAX_DICE];
static boolean s_Rolled = FALSE;

#define MINUS_X		264
#define PLUS_X		400
#define QTY_Y		8
#define QTY_H		40
#define TYPE_Y		58
#define TYPE_H		44
#define DIE_Y		112
#define DIE_S		72		// lado del dado
#define DIE_STEP	78
#define SUM_Y		194
#define ROLL_X		8
#define ROLL_Y		252
#define ROLL_W		464
#define ROLL_H		60

static void Num (char *s, unsigned v)
{
	char t[12];
	int n = 0;
	do { t[n++] = '0' + v % 10; v /= 10; } while (v);
	while (n) *s++ = t[--n];
	*s = 0;
}

static int DieX (unsigned i)
{
	return LCD_W / 2 - (int) (s_Count * DIE_STEP - (DIE_STEP - DIE_S)) / 2 + i * DIE_STEP;
}

static void DrawDie (CLcd *p, unsigned i, unsigned v, u16 bg)
{
	char s[8];
	Num (s, v);
	p->Button (DieX (i), DIE_Y, DIE_S, DIE_S, s, v >= 10 ? 3 : 4, bg, INK);
}

static void DrawSum (CLcd *p)
{
	p->Fill (0, SUM_Y, LCD_W, 48, RED);
	if (!s_Rolled) return;
	unsigned sum = 0;
	for (unsigned i = 0; i < s_Count; i++) sum += s_Value[i];
	char s[24], n[8];
	strcpy (s, "SUMA ");
	Num (n, sum);
	strcat (s, n);
	p->TextC (LCD_W / 2, SUM_Y, s, 3, WHITE, RED);
}

static void DrawDice (CLcd *p)
{
	p->Fill (0, DIE_Y, LCD_W, DIE_S, RED);
	for (unsigned i = 0; i < s_Count; i++)
	{
		if (s_Rolled) DrawDie (p, i, s_Value[i], WHITE);
		else p->Fill (DieX (i), DIE_Y, DIE_S, DIE_S, DEEP);
	}
	DrawSum (p);
}

static void DrawQty (CLcd *p)
{
	char s[2] = {(char) ('0' + s_Count), 0};
	p->Fill (MINUS_X + 64, 4, PLUS_X - MINUS_X - 64, 48, RED);
	p->TextC ((MINUS_X + 64 + PLUS_X) / 2, 4, s, 3, WHITE, RED);
}

static void DrawTypes (CLcd *p)
{
	for (unsigned i = 0; i < NTYPE; i++)
	{
		boolean sel = i == s_Type;
		p->Button (8 + i * 67, TYPE_Y, 64, TYPE_H, s_TypeName[i], 2, sel ? WHITE : DEEP, sel ? INK : WHITE);
	}
}

static void DrawAll (CLcd *p)
{
	p->Fill (0, 0, LCD_W, LCD_H, RED);
	MenuButton (p);
	p->Text (114, 20, "DADOS", 2, SUN, RED);
	p->Text (200, 24, "CUANTOS", 1, DIM, RED);
	p->Button (MINUS_X, QTY_Y, 64, QTY_H, "-", 2, DEEP, WHITE);
	p->Button (PLUS_X, QTY_Y, 72, QTY_H, "+", 2, DEEP, WHITE);
	DrawQty (p);
	DrawTypes (p);
	DrawDice (p);
	p->Button (ROLL_X, ROLL_Y, ROLL_W, ROLL_H, "LANZAR", 3, SUN, INK);
}

static void Roll (TApp &app)
{
	CLcd *p = app.pLcd;
	unsigned n = s_Sides[s_Type];
	s_Rolled = FALSE;
	DrawSum (p);

	// unos 1,2 s de números al azar que se van frenando
	for (unsigned f = 0; f < 12; f++)
	{
		for (unsigned i = 0; i < s_Count; i++)
		{
			DrawDie (p, i, 1 + app.pRandom->GetNumber () % n, SUN);
		}
		CTimer::SimpleMsDelay (40 + f * 12);
	}

	for (unsigned i = 0; i < s_Count; i++)
	{
		s_Value[i] = 1 + app.pRandom->GetNumber () % n;
	}
	s_Rolled = TRUE;
	DrawDice (p);
}

void Dados (TApp &app)
{
	CLcd *p = app.pLcd;
	DrawAll (p);

	while (1)
	{
		TTouchEvent ev = app.pTouch->Poll ();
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

		if (In (ev, MINUS_X, QTY_Y, 64, QTY_H, 4))
		{
			if (s_Count > 1) { s_Count--; s_Rolled = FALSE; DrawQty (p); DrawDice (p); }
		}
		else if (In (ev, PLUS_X, QTY_Y, 72, QTY_H, 4))
		{
			if (s_Count < MAX_DICE) { s_Count++; s_Rolled = FALSE; DrawQty (p); DrawDice (p); }
		}
		else if (ev.y >= TYPE_Y - 4 && ev.y < TYPE_Y + TYPE_H + 4)
		{
			unsigned i = ev.x < 6 ? 0 : (ev.x - 6) / 67;
			if (i >= NTYPE) i = NTYPE - 1;
			if (i != s_Type) { s_Type = i; s_Rolled = FALSE; DrawTypes (p); DrawDice (p); }
		}
		else if (ev.y >= DIE_Y - 4)
		{
			// LANZAR, o tocar en cualquier parte de la zona de los dados
			Roll (app);
			app.pTouch->Flush ();
		}
	}
}
