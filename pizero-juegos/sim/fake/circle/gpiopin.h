#pragma once
#include <circle/types.h>
#define LOW 0
#define HIGH 1
enum TGPIOMode { GPIOModeInput, GPIOModeOutput, GPIOModeInputPullUp, GPIOModeInputPullDown };
void SimPinWrite (unsigned pin, unsigned v);
unsigned SimPinRead (unsigned pin);
class CGPIOPin { public:
	CGPIOPin (unsigned pin, TGPIOMode) : m_pin (pin) {}
	void Write (unsigned v) { SimPinWrite (m_pin, v); }
	unsigned Read (void) { return SimPinRead (m_pin); }
	unsigned m_pin;
};
