#pragma once
#include <circle/types.h>
void SimSPIWrite (unsigned cs, const u8 *p, unsigned n);
void SimSPIWriteRead (unsigned cs, const u8 *tx, u8 *rx, unsigned n);
class CSPIMaster { public:
	CSPIMaster (unsigned = 500000, unsigned = 0, unsigned = 0) {}
	boolean Initialize (void) { return TRUE; }
	void SetClock (unsigned) {}
	int Write (unsigned cs, const void *p, unsigned n) { SimSPIWrite (cs, (const u8 *) p, n); return n; }
	int WriteRead (unsigned cs, const void *tx, void *rx, unsigned n) { SimSPIWriteRead (cs, (const u8 *) tx, (u8 *) rx, n); return n; }
};
