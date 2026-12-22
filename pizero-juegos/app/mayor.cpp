//
// Mayor o menor: hay una carta a la vista; adivinar si la siguiente será mayor o menor.
// Acierto suma 1 punto y se sigue; si sale igual no pasa nada; si falla, se pierde la racha.
//
#include "games.h"
#include <circle/util.h>

enum { CHOOSE, RIGHT, TIE, LOST };

static unsigned s_Cur = 0, s_Next = 0;		// 1..13 (A..K); 0 = todavía no hay
static unsigned s_Score = 0, s_Best = 0;
static int s_Phase = CHOOSE;

static TConfirm s_New = {330, 264, 142, 44, "NUEVA", FALSE, 0};

#define CARD_Y		60
#define CARD_W		130
#define CARD_H		184
#define LEFT_X		20
#define RIGHT_X		330
#define MID_X		162
#define MID_W		156
#define HI_Y		60
#define LO_Y		160
#define BTN_H		84

static const char *Rank (unsigned r)
{
	static const char *s_Names[14] = {"", "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K"};
	return s_Names[r];
}

static void DrawCard (CLcd *p, int x, unsigned r, u16 color)
{
	p->Fill (x, CARD_Y, CARD_W, CARD_H, WHITE);
	p->TextC (x + CARD_W / 2, CARD_Y + (CARD_H - 96) / 2, Rank (r), 6, color, WHITE);
}

static void DrawBack (CLcd *p, int x)
{
	p->Fill (x, CARD_Y, CARD_W, CARD_H, SUN);
	p->Fill (x + 8, CARD_Y + 8, CARD_W - 16, CARD_H - 16, DEEP);
	p->TextC (x + CARD_W / 2, CARD_Y + (CARD_H - 96) / 2, "?", 6, SUN, DEEP);
}

static void Num (char *s, unsigned v)
{
	char t[12];
	int n = 0;
	do { t[n++] = '0' + v % 10; v /= 10; } while (v);
	while (n) *s++ = t[--n];
	*s = 0;
}

static void DrawScore (CLcd *p)
{
	char s[24], n[8];
	p->Fill (0, 256, 324, 64, RED);
	strcpy (s, "PUNTOS ");
	Num (n, s_Score);
	strcat (s, n);
	p->Text (20, 260, s, 2, WHITE, RED);
	strcpy (s, "RECORD ");
	Num (n, s_Best);
	strcat (s, n);
	p->Text (20, 292, s, 1, DIM, RED);
}

static void DrawMiddle (CLcd *p)
{
	p->Fill (MID_X, HI_Y, MID_W, LO_Y + BTN_H - HI_Y, RED);
	if (s_Phase == CHOOSE)
	{
		p->Button (MID_X, HI_Y, MID_W, BTN_H, "MAYOR", 3, SUN, INK);
		p->Button (MID_X, LO_Y, MID_W, BTN_H, "MENOR", 3, WHITE, INK);
		return;
	}
	const char *pMsg = s_Phase == RIGHT ? "BIEN!" : s_Phase == TIE ? "IGUAL" : "FALLO";
	p->TextC (MID_X + MID_W / 2, 100, pMsg, 3, s_Phase == LOST ? WHITE : SUN, RED);
	p->TextC (MID_X + MID_W / 2, 170, "TOCA PARA", 1, WHITE, RED);
	p->TextC (MID_X + MID_W / 2, 186, s_Phase == LOST ? "JUGAR OTRA" : "SEGUIR", 1, WHITE, RED);
}

static void DrawAll (CLcd *p)
{
	p->Fill (0, 0, LCD_W, LCD_H, RED);
	MenuButton (p);
	p->Text (114, 20, "MAYOR O MENOR", 2, SUN, RED);
	DrawCard (p, LEFT_X, s_Cur, INK);
	if (s_Phase == CHOOSE) DrawBack (p, RIGHT_X);
	else DrawCard (p, RIGHT_X, s_Next, s_Phase == LOST ? RED : INK);
	DrawMiddle (p);
	DrawScore (p);
	s_New.bAsking = FALSE;
	s_New.Draw (p);
}

static void NewGame (TApp &app)
{
	s_Cur = 1 + app.pRandom->GetNumber () % 13;
	s_Score = 0;
	s_Phase = CHOOSE;
}

static void Guess (TApp &app, boolean bHigher)
{
	CLcd *p = app.pLcd;

	// la carta tapada "baraja" un momento antes de mostrarse
	for (unsigned f = 0; f < 10; f++)
	{
		DrawCard (p, RIGHT_X, 1 + app.pRandom->GetNumber () % 13, DIM);
		CTimer::SimpleMsDelay (50 + f * 10);
	}

	s_Next = 1 + app.pRandom->GetNumber () % 13;
	if (s_Next == s_Cur) s_Phase = TIE;
	else if ((s_Next > s_Cur) == bHigher)
	{
		s_Phase = RIGHT;
		s_Score++;
		if (s_Score > s_Best) s_Best = s_Score;
	}
	else s_Phase = LOST;

	DrawCard (p, RIGHT_X, s_Next, s_Phase == LOST ? RED : INK);
	DrawMiddle (p);
	DrawScore (p);
}

void Mayor (TApp &app)
{
	CLcd *p = app.pLcd;
	if (s_Cur == 0) NewGame (app);
	DrawAll (p);

	while (1)
	{
		TTouchEvent ev = app.pTouch->Poll ();
		s_New.Update (p);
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
		if (s_New.Tap (p, ev))
		{
			NewGame (app);
			DrawAll (p);
			continue;
		}
		if (In (ev, s_New.x, s_New.y, s_New.w, s_New.h, 4))
		{
			continue;		// primer toque de NUEVA: queda preguntando
		}

		if (s_Phase == CHOOSE)
		{
			if (In (ev, MID_X, HI_Y, MID_W, BTN_H, 6)) Guess (app, TRUE);
			else if (In (ev, MID_X, LO_Y, MID_W, BTN_H, 6)) Guess (app, FALSE);
			app.pTouch->Flush ();
		}
		else
		{
			if (s_Phase == LOST) NewGame (app);
			else { s_Cur = s_Next; s_Phase = CHOOSE; }
			DrawCard (p, LEFT_X, s_Cur, INK);
			DrawBack (p, RIGHT_X);
			DrawMiddle (p);
			DrawScore (p);
		}
	}
}
