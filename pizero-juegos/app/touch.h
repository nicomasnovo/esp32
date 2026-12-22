//
// Táctil XPT2046 (SPI CE1 + línea de toque en GPIO17).
// Promedia varias lecturas por toque porque el panel es ruidoso.
//
#ifndef _touch_h
#define _touch_h

#include <circle/spimaster.h>
#include <circle/gpiopin.h>
#include <circle/types.h>

#define TOUCH_CS		1		// SPI CE1
#define TOUCH_SPI_CLOCK		1000000
#define PIN_TOUCH_IRQ		17
#define HOLD_US			5000000		// mantener 5 s

// Calibración por defecto (la típica de estas pantallas en apaisado).
// Se reemplaza desde el menú: mantener 5 s y tocar las 3 cruces.
#define TOUCH_DEF_SWAP		1
#define TOUCH_DEF_A0		3936	// canal que da la X de pantalla: valor en x=0
#define TOUCH_DEF_A1		227	//   ... y en x=480
#define TOUCH_DEF_B0		268	// canal que da la Y: valor en y=0
#define TOUCH_DEF_B1		3880	//   ... y en y=320

enum TTouchType { TouchNone, TouchTap, TouchHold };

struct TTouchEvent
{
	TTouchType Type;
	int x, y;		// en pixeles de pantalla
	int RawX, RawY;		// lecturas crudas del chip (para calibrar)
};

class CTouch
{
public:
	CTouch (CSPIMaster *pSPI);

	boolean Pressed (void);
	TTouchEvent Poll (void);	// no bloquea; devuelve el toque al soltar
	void Flush (void);		// ignora el toque actual hasta que se suelte

	void SetCal (boolean bSwap, int a0, int a1, int b0, int b1);
	void GetCal (boolean *pSwap, int *a0, int *a1, int *b0, int *b1);

private:
	boolean ReadRaw (int *pX, int *pY);
	int Sample (u8 cmd);

	CSPIMaster *m_pSPI;
	CGPIOPin m_IRQ;

	enum { Idle, Down, WaitUp } m_State;
	unsigned m_T0, m_LastSample, m_UpSince;
	boolean m_bUp;
	int m_SumX, m_SumY, m_N;

	boolean m_bSwap;
	int m_A0, m_A1, m_B0, m_B1;
};

#endif
