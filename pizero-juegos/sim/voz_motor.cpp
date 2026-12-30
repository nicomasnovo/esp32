//
// Simulador: en vez de sonar, escribe qué diría. El parlante "conecta" a los 4 segundos.
//   VOZ=nunca  -> el parlante no aparece     VOZ=falta -> no están los audios en la SD
//
#include "voz_motor.h"
#include <circle/timer.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool Modo (const char *s) { const char *v = getenv ("VOZ"); return v && !strcmp (v, s); }
static bool s_bIniciado;
static unsigned s_T0;

boolean VozMotorIniciar (void)
{
	if (Modo ("falta")) return FALSE;
	if (!s_bIniciado) s_T0 = CTimer::GetClockTicks ();
	return s_bIniciado = true;
}
boolean VozMotorLista (void) { return s_bIniciado && !Modo ("nunca") && CTimer::GetClockTicks () - s_T0 > 4000000; }
const char *VozMotorEstado (void) { return "BUSCANDO EL PARLANTE"; }
void VozMotorDecir (unsigned n, int d) { if (VozMotorLista ()) printf ("  VOZ: %u%s\n", n, d >= 0 ? " y el final" : ""); }
void VozMotorCallar (void) { if (VozMotorLista ()) printf ("  VOZ: callar\n"); }
