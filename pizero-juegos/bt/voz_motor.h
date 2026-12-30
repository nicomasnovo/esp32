//
// La voz del bingo: Bluetooth y audios corriendo en segundo plano.
// En el simulador se reemplaza por sim/voz_motor.cpp.
//
#ifndef _voz_motor_h
#define _voz_motor_h

#include <circle/types.h>
#include "audios.h"

#define VOZ_PARLANTE	"5775"		// nombre Bluetooth del parlante

boolean VozMotorIniciar (void);		// demora menos de un segundo; FALSE si faltan los audios en la SD
boolean VozMotorLista (void);		// ¿el parlante está conectado?
const char *VozMotorEstado (void);	// en qué anda, para mostrar
void VozMotorDecir (unsigned nAudio, int nDespues = -1);	// corta lo que esté sonando
void VozMotorCallar (void);

#endif
