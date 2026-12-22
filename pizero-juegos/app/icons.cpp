//
// Íconos de los menús (ver icons.h).
//
#include "icons.h"

static const u16 GOLD = RGB (0xff, 0xd8, 0x5a);

static void Frame (CLcd *p, int x, int y, int w, int h, int t, u16 line, u16 fill)
{
	p->Fill (x, y, w, h, line);
	p->Fill (x + t, y + t, w - 2 * t, h - 2 * t, fill);
}

static void Die (CLcd *p, int cx, int cy, int s)
{
	int h = s * 42 / 100;
	Frame (p, cx - h, cy - h, 2 * h, 2 * h, 3, INK, WHITE);
	int d = h / 2, r = s / 14 + 1;
	p->Circle (cx - d, cy - d, r, INK);
	p->Circle (cx + d, cy - d, r, INK);
	p->Circle (cx, cy, r, INK);
	p->Circle (cx - d, cy + d, r, INK);
	p->Circle (cx + d, cy + d, r, INK);
}

static void Dial (CLcd *p, int cx, int cy, int r)
{
	p->Circle (cx, cy, r, INK);
	p->Circle (cx, cy, r - 4, WHITE);
	p->Fill (cx - 1, cy - r + 6, 3, 4, INK);	// marcas de 12, 3, 6 y 9
	p->Fill (cx - 1, cy + r - 9, 3, 4, INK);
	p->Fill (cx - r + 6, cy - 1, 4, 3, INK);
	p->Fill (cx + r - 9, cy - 1, 4, 3, INK);
}

static void Clock (CLcd *p, int cx, int cy, int s)
{
	int r = s * 45 / 100;
	Dial (p, cx, cy, r);
	p->Line (cx, cy, cx, cy - r * 6 / 10, 4, INK);
	p->Line (cx, cy, cx + r * 45 / 100, cy + r * 15 / 100, 4, INK);
	p->Circle (cx, cy, 3, RED);
}

static void Stopwatch (CLcd *p, int cx, int cy, int s)
{
	int r = s * 38 / 100;
	cy += s / 14;
	p->Fill (cx - s / 10, cy - r - s / 7, s / 5, s / 10, INK);	// botón de arriba
	p->Fill (cx - 2, cy - r - s / 14, 4, s / 14 + 2, INK);
	Dial (p, cx, cy, r);
	p->Line (cx, cy, cx + r * 4 / 10, cy - r * 5 / 10, 4, RED);
	p->Circle (cx, cy, 3, INK);
}

static void Calc (CLcd *p, int cx, int cy, int s)
{
	int w = s * 70 / 100, h = s * 90 / 100;
	int x = cx - w / 2, y = cy - h / 2;
	p->Fill (x, y, w, h, INK);
	p->Fill (x + 4, y + 4, w - 8, h / 4, WHITE);		// pantalla
	int ky = y + 4 + h / 4 + 4, kh = (y + h - 4 - ky - 6) / 3, kw = (w - 8 - 6) / 3;
	for (int r = 0; r < 3; r++)
	{
		for (int c = 0; c < 3; c++)
		{
			p->Fill (x + 4 + c * (kw + 3), ky + r * (kh + 3), kw, kh, r == 2 && c == 2 ? SUN : DIM);
		}
	}
}

static void Ball (CLcd *p, int cx, int cy, int s, u16 bg)
{
	int r = s * 45 / 100;
	p->Circle (cx, cy, r, INK);
	p->Circle (cx, cy, r - 4, WHITE);
	p->TextC (cx, cy - 16, "7", 2, RED, WHITE);
}

static void Grid (CLcd *p, int cx, int cy, int s, u16 bg)
{
	int h = s * 45 / 100, c = s * 15 / 100;
	p->Fill (cx - c - 1, cy - h, 3, 2 * h, INK);
	p->Fill (cx + c - 1, cy - h, 3, 2 * h, INK);
	p->Fill (cx - h, cy - c - 1, 2 * h, 3, INK);
	p->Fill (cx - h, cy + c - 1, 2 * h, 3, INK);
	int d = c * 6 / 10;				// X al centro
	p->Line (cx - d, cy - d, cx + d, cy + d, 3, RED);
	p->Line (cx - d, cy + d, cx + d, cy - d, 3, RED);
	int ox = cx + 2 * c, oy = cy - 2 * c;		// O arriba a la derecha
	p->Circle (ox, oy, d + 1, INK);
	p->Circle (ox, oy, d - 2, bg);
}

static void Cards (CLcd *p, int cx, int cy, int s)
{
	int w = s * 50 / 100, h = s * 70 / 100;
	Frame (p, cx - w / 2 - s / 7, cy - h / 2 - s / 12, w, h, 3, INK, DEEP);
	int x = cx - w / 2 + s / 7, y = cy - h / 2 + s / 12;
	Frame (p, x, y, w, h, 3, INK, WHITE);
	p->TextC (x + w / 2, y + (h - 32) / 2, "A", 2, RED, WHITE);
}

static void Hourglass (CLcd *p, int cx, int cy, int s)
{
	int h = s * 42 / 100, w = s * 32 / 100;
	p->Fill (cx - w - 4, cy - h - 4, 2 * w + 8, 5, INK);
	p->Fill (cx - w - 4, cy + h, 2 * w + 8, 5, INK);
	for (int dy = 0; dy < h; dy++)
	{
		int hw = 2 + (w - 2) * dy / h;		// angosto en el cuello (centro)
		p->Fill (cx - hw, cy - dy - 1, 2 * hw, 1, INK);		// mitad de arriba
		p->Fill (cx - hw, cy + dy, 2 * hw, 1, INK);		// mitad de abajo
		if (hw > 4)
		{
			// arena: un poco arriba (junto al cuello) y más abajo
			p->Fill (cx - hw + 3, cy - dy - 1, 2 * hw - 6, 1, dy < h / 3 ? RED : WHITE);
			p->Fill (cx - hw + 3, cy + dy, 2 * hw - 6, 1, dy > h / 2 ? RED : WHITE);
		}
	}
}

static void Coin (CLcd *p, int cx, int cy, int s)
{
	int r = s * 45 / 100;
	p->Circle (cx, cy, r, INK);
	p->Circle (cx, cy, r - 3, GOLD);
	p->Circle (cx, cy, r - 8, INK);
	p->Circle (cx, cy, r - 10, GOLD);
	p->TextC (cx, cy - 16, "$", 2, INK, GOLD);
}

static void Plus (CLcd *p, int cx, int cy, int s)
{
	int w = s * 80 / 100, h = s * 60 / 100;
	p->Fill (cx - w / 2, cy - h / 2, w, h, INK);
	p->TextC (cx, cy - 16, "+1", 2, WHITE, INK);
}

static void Ticket (CLcd *p, int cx, int cy, int s, u16 bg)
{
	int w = s * 84 / 100, h = s * 56 / 100;
	p->Fill (cx - w / 2, cy - h / 2, w, h, INK);
	p->Circle (cx - w / 2, cy, h / 5, bg);		// muescas de los lados
	p->Circle (cx + w / 2, cy, h / 5, bg);
	p->TextC (cx, cy - 16, "?", 2, SUN, INK);
}

void DrawIcon (CLcd *p, TIcon icon, int cx, int cy, int s, u16 bg)
{
	switch (icon)
	{
	case IconDie:		Die (p, cx, cy, s);		break;
	case IconClock:		Clock (p, cx, cy, s);		break;
	case IconCalc:		Calc (p, cx, cy, s);		break;
	case IconBall:		Ball (p, cx, cy, s, bg);	break;
	case IconGrid:		Grid (p, cx, cy, s, bg);	break;
	case IconCards:		Cards (p, cx, cy, s);		break;
	case IconStopwatch:	Stopwatch (p, cx, cy, s);	break;
	case IconHourglass:	Hourglass (p, cx, cy, s);	break;
	case IconCoin:		Coin (p, cx, cy, s);		break;
	case IconPlus:		Plus (p, cx, cy, s);		break;
	case IconTicket:	Ticket (p, cx, cy, s, bg);	break;
	default:		break;
	}
}
