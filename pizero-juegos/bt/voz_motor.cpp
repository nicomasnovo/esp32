#include "voz_motor.h"
#include "hal_circle.h"
#include "parlante.h"
#include <circle/bcm2835int.h>
#include <circle/interrupt.h>
#include <circle/synchronize.h>
#include <circle/usertimer.h>

// Acá deja audios.bin el firmware de la Pi al encender (línea "initramfs" de sd/config.txt)
#define AUDIOS_DIR	0x0C000000

#define TICK_US		1000

// Todo el Bluetooth corre dentro de estas dos interrupciones, que nunca se pisan entre sí:
// una cada 1 ms, y otra cuando el chip tiene datos o espacio.
static void Trabajar (void)
{
	for (unsigned i = 0; i < 8 && ParlantePoll (); i++) {}
}

static void TimerIRQ (CUserTimer *pTimer, void *)
{
	pTimer->Start (TICK_US);
	Trabajar ();
}

static void UartIRQ (void *)
{
	Trabajar ();
}

boolean VozMotorIniciar (void)
{
	static boolean s_bIniciado = FALSE;
	if (s_bIniciado)
	{
		return TRUE;
	}
	if (!AudiosAbrir ((const void *) AUDIOS_DIR))
	{
		return FALSE;
	}
	s_bIniciado = TRUE;

	static CInterruptSystem Interrupt;
	static CUserTimer Timer (&Interrupt, TimerIRQ);
	ParlanteInit (VOZ_PARLANTE, 0);
	Interrupt.Initialize ();
	hal_uart_usar_irq ();
	Interrupt.ConnectIRQ (ARM_IRQ_UART, UartIRQ, 0);
	Timer.Initialize ();
	Timer.Start (TICK_US);
	return TRUE;
}

boolean VozMotorLista (void)
{
	return ParlanteConectado ();
}

const char *VozMotorEstado (void)
{
	switch (ParlanteEtapa ())
	{
	case EtapaBuscando:	return "BUSCANDO EL PARLANTE";
	case EtapaConectando:	return "CONECTANDO";
	case EtapaListo:	return "CONECTADO";
	case EtapaFallo:	return "FALLO EL BLUETOOTH";
	default:		return "ENCENDIENDO EL BLUETOOTH";
	}
}

void VozMotorDecir (unsigned nAudio, int nDespues)
{
	EnterCritical ();
	AudiosElegir (nAudio, nDespues);
	ParlanteTocar (AudiosLeer);
	LeaveCritical ();
}

void VozMotorCallar (void)
{
	EnterCritical ();
	ParlanteCallar ();
	LeaveCritical ();
}
