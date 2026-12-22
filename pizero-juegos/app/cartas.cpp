//
// Anotador de cartas: dos equipos, +1 / -1, reiniciar con confirmación.
//
#include "games.h"

static int s_Score[2] = {0, 0};
static const char *s_Name[2] = {"NOSOTROS", "ELLOS"};

static TConfirm s_Reset = {300, 8, 172, 40, "REINICIAR", FALSE, 0};

#define HALF_W	240
#define BTN_Y	238
#define BTN_H	72
#define SCORE_Y	96

static void DrawScore (CLcd *p, unsigned t)
{
	int cx = t * HALF_W + HALF_W / 2;
	char s[3];
	int v = s_Score[t];
	if (v >= 10) { s[0] = '0' + v / 10; s[1] = '0' + v % 10; s[2] = 0; }
	else { s[0] = '0' + v; s[1] = 0; }
	p->Fill (cx - 70, SCORE_Y, 140, p->TextH (8), RED);
	p->TextC (cx, SCORE_Y, s, 8, WHITE, RED);
}

static void DrawAll (CLcd *p)
{
	p->Fill (0, 0, LCD_W, LCD_H, RED);
	MenuButton (p);
	p->Text (114, 20, "CONTADOR", 2, SUN, RED);
	s_Reset.bAsking = FALSE;
	s_Reset.Draw (p);
	p->Fill (HALF_W - 2, 58, 4, LCD_H - 58, DEEP);

	for (unsigned t = 0; t < 2; t++)
	{
		int x0 = t * HALF_W;
		p->TextC (x0 + HALF_W / 2, 64, s_Name[t], 2, SUN, RED);
		DrawScore (p, t);
		p->Button (x0 + 12, BTN_Y, 70, BTN_H, "-1", 3, DEEP, WHITE);
		p->Button (x0 + 92, BTN_Y, 136, BTN_H, "+1", 4, SUN, INK);
	}
}

void Cartas (TApp &app)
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
		if (In (ev, s_Reset.x, s_Reset.y, s_Reset.w, s_Reset.h, 4) || s_Reset.bAsking)
		{
			if (s_Reset.Tap (p, ev))
			{
				s_Score[0] = s_Score[1] = 0;
				DrawScore (p, 0);
				DrawScore (p, 1);
			}
			continue;
		}

		unsigned t = ev.x < HALF_W ? 0 : 1;
		int x0 = t * HALF_W;
		if (In (ev, x0 + 92, BTN_Y, 136, BTN_H, 6))
		{
			if (s_Score[t] < 99) s_Score[t]++;
			DrawScore (p, t);
		}
		else if (In (ev, x0 + 12, BTN_Y, 70, BTN_H, 6))
		{
			if (s_Score[t] > 0) s_Score[t]--;
			DrawScore (p, t);
		}
	}
}
