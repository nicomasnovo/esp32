#pragma once
#include <circle/types.h>
u32 SimRandom (void);
class CBcmRandomNumberGenerator { public: u32 GetNumber (void) { return SimRandom (); } };
