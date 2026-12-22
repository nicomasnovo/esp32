#ifndef _kernel_h
#define _kernel_h

#include <circle/actled.h>
#include <circle/spimaster.h>
#include <circle/bcmrandom.h>
#include <circle/types.h>
#include "lcd.h"
#include "touch.h"

enum TShutdownMode
{
	ShutdownNone,
	ShutdownHalt,
	ShutdownReboot
};

class CKernel
{
public:
	CKernel (void);
	boolean Initialize (void);
	TShutdownMode Run (void);

private:
	void DrawHome (void);
	void DrawCategory (unsigned c);
	void Category (unsigned c, struct TApp &app);
	void Calibrate (void);

	CActLED m_ActLED;
	CSPIMaster m_SPI;
	CLcd m_Lcd;
	CTouch m_Touch;
	CBcmRandomNumberGenerator m_Random;
};

#endif
