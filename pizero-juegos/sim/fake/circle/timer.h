#pragma once
#include <circle/types.h>
#define CLOCKHZ 1000000
class CTimer { public:
	static void SimpleMsDelay (unsigned ms);
	static void SimpleusDelay (unsigned us);
	static unsigned GetClockTicks (void);
};
