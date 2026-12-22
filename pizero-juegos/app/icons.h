//
// Íconos simples para los menús, dibujados con rectángulos, círculos y líneas.
// Se dibujan centrados en (cx, cy), en un cuadrado de lado s, sobre fondo bg.
//
#ifndef _icons_h
#define _icons_h

#include "lcd.h"

enum TIcon
{
	IconNone,
	IconDie,		// dado
	IconClock,		// reloj
	IconCalc,		// calculadora
	IconBall,		// bola de bingo
	IconGrid,		// gato
	IconCards,		// cartas
	IconStopwatch,		// cronómetro
	IconHourglass,		// reloj de arena
	IconCoin,		// moneda
	IconPlus,		// contador "+1"
	IconTicket		// sorteo
};

void DrawIcon (CLcd *p, TIcon icon, int cx, int cy, int s, u16 bg);

#endif
