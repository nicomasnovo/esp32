//
// Lo que comparten los juegos.
//
#ifndef _games_h
#define _games_h

#include "lcd.h"
#include "touch.h"
#include <circle/bcmrandom.h>
#include <circle/timer.h>

struct TApp
{
	CLcd *pLcd;
	CTouch *pTouch;
	CBcmRandomNumberGenerator *pRandom;
};

// ¿El toque cayó dentro del rectángulo? Con margen extra porque el táctil es impreciso.
static inline boolean In (const TTouchEvent &ev, int x, int y, int w, int h, int margin = 8)
{
	return ev.x >= x - margin && ev.x < x + w + margin && ev.y >= y - margin && ev.y < y + h + margin;
}

// Botón MENU arriba a la izquierda, igual en todos los juegos
#define MENU_X	8
#define MENU_Y	8
#define MENU_W	96
#define MENU_H	40

static inline void MenuButton (CLcd *pLcd)
{
	pLcd->Button (MENU_X, MENU_Y, MENU_W, MENU_H, "MENU", 2, DEEP, WHITE);
}

static inline boolean InMenu (const TTouchEvent &ev)
{
	return In (ev, MENU_X, MENU_Y, MENU_W, MENU_H);
}

// Botón que pide un segundo toque para confirmar (se cancela solo a los 3 s)
struct TConfirm
{
	int x, y, w, h;
	const char *pLabel;
	boolean bAsking;
	unsigned t0;

	void Draw (CLcd *pLcd)
	{
		if (bAsking) pLcd->Button (x, y, w, h, "SEGURO?", 2, SUN, INK);
		else pLcd->Button (x, y, w, h, pLabel, 2, DEEP, WHITE);
	}
	// devuelve TRUE cuando hay que ejecutar la acción
	boolean Tap (CLcd *pLcd, const TTouchEvent &ev)
	{
		if (!In (ev, x, y, w, h, 4)) { Cancel (pLcd); return FALSE; }
		if (bAsking) { bAsking = FALSE; Draw (pLcd); return TRUE; }
		bAsking = TRUE; t0 = CTimer::GetClockTicks (); Draw (pLcd);
		return FALSE;
	}
	void Cancel (CLcd *pLcd)
	{
		if (bAsking) { bAsking = FALSE; Draw (pLcd); }
	}
	void Update (CLcd *pLcd)
	{
		if (bAsking && CTimer::GetClockTicks () - t0 > 3000000) Cancel (pLcd);
	}
};

void Bingo (TApp &app);
void Cartas (TApp &app);
void Reloj (TApp &app);
void Gato (TApp &app);
void Dados (TApp &app);
void Crono (TApp &app);
void Mayor (TApp &app);
void Sorteo (TApp &app);
void Moneda (TApp &app);

#endif
