//
// Gato (tateti) para 2 jugadores, con marcador. Empieza uno y otro alternados.
//
#include "games.h"
#include <circle/util.h>

#define BX	14		// tablero
#define BY	14
#define CELL	92
#define STEP	98		// celda + separación
#define PX	318		// panel derecho
#define PW	154

enum { EMPTY = 0, PX_ = 1, PO = 2 };

static u8 s_Cell[9];
static u8 s_Turn = PX_, s_Starter = PX_;
static int s_Wins[3] = {0, 0, 0};	// [1]=X, [2]=O, [0]=empates
static int s_Over = 0;			// 0 jugando, 1 gana X, 2 gana O, 3 empate
static int s_Line[3];
static boolean s_Init = FALSE;

static TConfirm s_Reset = {PX, 272, PW, 40, "REINICIAR", FALSE, 0};

static const int s_Lines[8][3] = {
	{0, 1, 2}, {3, 4, 5}, {6, 7, 8},
	{0, 3, 6}, {1, 4, 7}, {2, 5, 8},
	{0, 4, 8}, {2, 4, 6}
};

static void CellCenter (int i, int *cx, int *cy)
{
	*cx = BX + (i % 3) * STEP + CELL / 2;
	*cy = BY + (i / 3) * STEP + CELL / 2;
}

static void DrawPiece (CLcd *p, u8 who, int cx, int cy, int size, u16 bg)
{
	if (who == PX_)
	{
		int d = size * 30 / 100;
		int t = size * 15 / 100;
		p->Line (cx - d, cy - d, cx + d, cy + d, t, SUN);
		p->Line (cx - d, cy + d, cx + d, cy - d, t, SUN);
	}
	else if (who == PO)
	{
		p->Circle (cx, cy, size * 37 / 100, WHITE);
		p->Circle (cx, cy, size * 23 / 100, bg);
	}
}

static void DrawCell (CLcd *p, int i)
{
	int x = BX + (i % 3) * STEP, y = BY + (i / 3) * STEP;
	p->Fill (x, y, CELL, CELL, DEEP);
	int cx, cy;
	CellCenter (i, &cx, &cy);
	DrawPiece (p, s_Cell[i], cx, cy, CELL, DEEP);
}

static void DrawNum (CLcd *p, int y, const char *label, int v, u16 color)
{
	char s[16];
	strcpy (s, label);
	unsigned n = strlen (s);
	if (v >= 10) s[n++] = '0' + v / 10 % 10;
	s[n++] = '0' + v % 10;
	s[n++] = ' ';
	s[n] = 0;
	p->Text (PX, y, s, 2, color, RED);
}

static void DrawPanel (CLcd *p)
{
	p->Fill (PX, 56, PW, 210, RED);
	if (s_Over == 0)
	{
		p->Text (PX, 62, "TURNO", 2, WHITE, RED);
		p->Fill (PX + 30, 88, 90, 90, DEEP);
		DrawPiece (p, s_Turn, PX + 75, 133, 90, DEEP);
	}
	else if (s_Over == 3)
	{
		p->Text (PX, 62, "EMPATE", 3, SUN, RED);
		p->Text (PX, 134, "TOCA PARA", 2, WHITE, RED);
		p->Text (PX, 154, "SEGUIR", 2, WHITE, RED);
	}
	else
	{
		p->Text (PX, 62, "GANA", 3, SUN, RED);
		p->Fill (PX + 96, 58, 56, 56, DEEP);
		DrawPiece (p, (u8) s_Over, PX + 124, 86, 56, DEEP);
		p->Text (PX, 134, "TOCA PARA", 2, WHITE, RED);
		p->Text (PX, 154, "SEGUIR", 2, WHITE, RED);
	}
	DrawNum (p, 196, "X  ", s_Wins[1], SUN);
	DrawNum (p, 218, "O  ", s_Wins[2], WHITE);
	DrawNum (p, 240, "=  ", s_Wins[0], DIM);
}

static void DrawWinLine (CLcd *p)
{
	int x0, y0, x1, y1;
	CellCenter (s_Line[0], &x0, &y0);
	CellCenter (s_Line[2], &x1, &y1);
	// alargar un poco más allá de las fichas
	int dx = (x1 - x0) / 5, dy = (y1 - y0) / 5;
	p->Line (x0 - dx, y0 - dy, x1 + dx, y1 + dy, 10, s_Over == PX_ ? WHITE : SUN);
}

static void DrawAll (CLcd *p)
{
	p->Fill (0, 0, LCD_W, LCD_H, RED);
	for (int i = 0; i < 9; i++)
	{
		DrawCell (p, i);
	}
	if (s_Over == PX_ || s_Over == PO)
	{
		DrawWinLine (p);
	}
	p->Button (PX, MENU_Y, PW, MENU_H, "MENU", 2, DEEP, WHITE);
	DrawPanel (p);
	s_Reset.bAsking = FALSE;
	s_Reset.Draw (p);
}

static void NewRound (void)
{
	memset (s_Cell, 0, sizeof s_Cell);
	s_Turn = s_Starter;
	s_Over = 0;
}

static void CheckEnd (void)
{
	for (int l = 0; l < 8; l++)
	{
		u8 a = s_Cell[s_Lines[l][0]];
		if (a != EMPTY && a == s_Cell[s_Lines[l][1]] && a == s_Cell[s_Lines[l][2]])
		{
			s_Over = a;
			memcpy (s_Line, s_Lines[l], sizeof s_Line);
			s_Wins[a]++;
			return;
		}
	}
	for (int i = 0; i < 9; i++)
	{
		if (s_Cell[i] == EMPTY) return;
	}
	s_Over = 3;
	s_Wins[0]++;
}

// celda tocada o -1; los espacios entre celdas van a la más cercana
static int CellAt (const TTouchEvent &ev)
{
	if (ev.x < BX - 10 || ev.x >= BX + 2 * STEP + CELL + 10) return -1;
	if (ev.y < BY - 10 || ev.y >= BY + 2 * STEP + CELL + 10) return -1;
	int c = (ev.x - BX + (STEP - CELL) / 2) / STEP;
	int r = (ev.y - BY + (STEP - CELL) / 2) / STEP;
	if (c < 0) c = 0;
	if (c > 2) c = 2;
	if (r < 0) r = 0;
	if (r > 2) r = 2;
	return r * 3 + c;
}

void Gato (TApp &app)
{
	CLcd *p = app.pLcd;
	if (!s_Init)
	{
		NewRound ();
		s_Init = TRUE;
	}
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
		if (In (ev, PX, MENU_Y, PW, MENU_H))
		{
			return;
		}
		if (In (ev, s_Reset.x, s_Reset.y, s_Reset.w, s_Reset.h, 4) || s_Reset.bAsking)
		{
			if (s_Reset.Tap (p, ev))
			{
				s_Wins[0] = s_Wins[1] = s_Wins[2] = 0;
				s_Starter = PX_;
				NewRound ();
				DrawAll (p);
			}
			continue;
		}

		if (s_Over)
		{
			// tocar en cualquier lado: otra partida, empieza el otro
			s_Starter = s_Starter == PX_ ? PO : PX_;
			NewRound ();
			DrawAll (p);
			continue;
		}

		int i = CellAt (ev);
		if (i < 0 || s_Cell[i] != EMPTY)
		{
			continue;
		}
		s_Cell[i] = s_Turn;
		DrawCell (p, i);
		CheckEnd ();
		if (s_Over == PX_ || s_Over == PO)
		{
			DrawWinLine (p);
		}
		else if (!s_Over)
		{
			s_Turn = s_Turn == PX_ ? PO : PX_;
		}
		DrawPanel (p);
	}
}
