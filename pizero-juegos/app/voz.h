//
// El locutor del bingo: pregunta si se juega con voz y canta por el parlante Bluetooth.
// Si no se eligió voz o el parlante no está, las funciones no hacen nada.
//
#ifndef _voz_h
#define _voz_h

#include "games.h"

boolean VozPregunta (TApp &app);	// FALSE si se tocó MENU
void VozInicio (void);			// empieza una partida
void VozNumero (unsigned n, boolean bUltimo);
void VozCallar (void);

#endif
