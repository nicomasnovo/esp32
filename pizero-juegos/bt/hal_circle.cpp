//
// Chip Bluetooth de la Raspberry Pi Zero W (BCM43438), conectado dentro de la placa:
//   GPIO30 CTS, GPIO31 RTS, GPIO32 TXD, GPIO33 RXD (UART0), GPIO43 reloj de 32768 Hz, GPIO45 encendido.
//
// Se atiende llamando a hal_uart_poll (), a mano o desde la interrupción del puerto. El control de flujo (RTS/CTS) lo hace el hardware, así que si el
// programa se demora, el chip espera y no se pierde nada.
//
#include "hal_circle.h"
#include <circle/bcm2835.h>
#include <circle/bcmpropertytags.h>
#include <circle/gpioclock.h>
#include <circle/gpiopin.h>
#include <circle/machineinfo.h>
#include <circle/memio.h>
#include <circle/synchronize.h>
#include <circle/timer.h>

extern "C" {
#include "hal_uart_dma.h"
#include "hal_time_ms.h"
#include "hal_cpu.h"
}

#define FR_CTS		(1 << 0)
#define FR_BUSY		(1 << 3)
#define FR_RXFE		(1 << 4)
#define FR_TXFF		(1 << 5)
#define LCRH_FEN	(1 << 4)
#define LCRH_WLEN8	(3 << 5)
#define CR_UARTEN	(1 << 0)
#define CR_TXE		(1 << 8)
#define CR_RXE		(1 << 9)
#define CR_RTSEN	(1 << 14)
#define CR_CTSEN	(1 << 15)
#define INT_RX		(1 << 4)
#define INT_TX		(1 << 5)
#define INT_RT		(1 << 6)
#define DR_ERROR	0xF00

static void (*s_pRecibido) (void);
static void (*s_pEnviado) (void);
static const uint8_t *s_pTx;
static uint8_t *s_pRx;
static unsigned s_nTx, s_nRx;
static bool s_bIRQ;
static unsigned s_nTotalTx, s_nTotalRx, s_nErrores;

void hal_bt_encender (void)
{
	static CGPIOPin CTS (30, GPIOModeAlternateFunction3);
	static CGPIOPin RTS (31, GPIOModeAlternateFunction3);
	static CGPIOPin TXD (32, GPIOModeAlternateFunction3);
	static CGPIOPin RXD (33, GPIOModeAlternateFunction3);
	static CGPIOPin Reloj (43, GPIOModeAlternateFunction0);
	static CGPIOPin Encendido (45, GPIOModeOutput);
	static CGPIOClock Clock (GPIOClock2, GPIOClockSourceOscillator);

	CTS.SetPullMode (GPIOPullModeUp);
	RXD.SetPullMode (GPIOPullModeUp);
	RTS.SetPullMode (GPIOPullModeOff);
	TXD.SetPullMode (GPIOPullModeOff);

	Encendido.Write (LOW);
	Clock.Start (585, 3840, 1);		// 19,2 MHz / 585,9375 = 32768 Hz
	hal_uart_dma_init ();
	hal_uart_dma_set_baud (115200);
	CTimer::SimpleMsDelay (150);
	Encendido.Write (HIGH);
	CTimer::SimpleMsDelay (500);
}

void hal_bt_direccion (uint8_t *pAddr)
{
	CBcmPropertyTags Tags;
	TPropertyTagSerial Serial;
	u32 n = 0x112233;
	if (Tags.GetTag (PROPTAG_GET_BOARD_SERIAL, &Serial, sizeof Serial))
	{
		n = Serial.Serial[0];
	}
	pAddr[0] = 0xB8; pAddr[1] = 0x27; pAddr[2] = 0xEB;
	pAddr[3] = (n >> 16) ^ 0xAA; pAddr[4] = (n >> 8) ^ 0xAA; pAddr[5] = n ^ 0xAA;
}

void hal_uart_usar_irq (void)
{
	s_bIRQ = true;
}

int hal_uart_poll (void)
{
	bool bRecibido = false, bEnviado = false;

	PeripheralEntry ();
	while (s_nRx && !(read32 (ARM_UART0_FR) & FR_RXFE))
	{
		u32 d = read32 (ARM_UART0_DR);
		if (d & DR_ERROR) s_nErrores++;
		*s_pRx++ = d & 0xFF;
		s_nTotalRx++;
		if (--s_nRx == 0) bRecibido = true;
	}
	while (s_nTx && !(read32 (ARM_UART0_FR) & FR_TXFF))
	{
		write32 (ARM_UART0_DR, *s_pTx++);
		s_nTotalTx++;
		if (--s_nTx == 0) bEnviado = true;
	}
	if (s_bIRQ)	// pedir interrupción solo por lo que está pendiente
	{
		write32 (ARM_UART0_IMSC, (s_nTx ? INT_TX : 0) | (s_nRx ? INT_RX | INT_RT : 0));
	}
	PeripheralExit ();

	if (bRecibido && s_pRecibido) (*s_pRecibido) ();
	if (bEnviado && s_pEnviado) (*s_pEnviado) ();
	return bRecibido || bEnviado;
}

void hal_uart_estado (unsigned *pTx, unsigned *pRx, unsigned *pErr, int *pCTS)
{
	*pTx = s_nTotalTx;
	*pRx = s_nTotalRx;
	*pErr = s_nErrores;
	PeripheralEntry ();
	*pCTS = (read32 (ARM_UART0_FR) & FR_CTS) != 0;
	PeripheralExit ();
}

extern "C" {

void hal_uart_dma_init (void)
{
	s_nTx = s_nRx = 0;
}

void hal_uart_dma_set_block_received (void (*pCallback) (void)) { s_pRecibido = pCallback; }
void hal_uart_dma_set_block_sent (void (*pCallback) (void)) { s_pEnviado = pCallback; }
void hal_uart_dma_set_csr_irq_handler (void (*) (void)) {}
void hal_uart_dma_set_sleep (uint8_t) {}

int hal_uart_dma_set_baud (uint32_t nBaud)
{
	unsigned nClock = CMachineInfo::Get ()->GetClockRate (CLOCK_ID_UART);
	unsigned nDiv64 = (unsigned) (((u64) nClock * 4 + nBaud / 2) / nBaud);	// divisor * 64

	PeripheralEntry ();
	// esperar a que salga lo pendiente, pero no para siempre
	for (unsigned t0 = CTimer::GetClockTicks (); (read32 (ARM_UART0_FR) & FR_BUSY) && CTimer::GetClockTicks () - t0 < 20000;) {}
	write32 (ARM_UART0_CR, 0);
	write32 (ARM_UART0_IMSC, 0);
	write32 (ARM_UART0_ICR, 0x7FF);
	write32 (ARM_UART0_IBRD, nDiv64 >> 6);
	write32 (ARM_UART0_FBRD, nDiv64 & 0x3F);
	write32 (ARM_UART0_LCRH, LCRH_FEN | LCRH_WLEN8);
	write32 (ARM_UART0_CR, CR_UARTEN | CR_TXE | CR_RXE | CR_RTSEN | CR_CTSEN);
	PeripheralExit ();
	return 0;
}

void hal_uart_dma_send_block (const uint8_t *pBuffer, uint16_t nLength)
{
	s_pTx = pBuffer;
	s_nTx = nLength;
}

void hal_uart_dma_receive_block (uint8_t *pBuffer, uint16_t nLength)
{
	s_pRx = pBuffer;
	s_nRx = nLength;
}

uint32_t hal_time_ms (void)
{
	return (uint32_t) (CTimer::GetClockTicks64 () / 1000);
}

// sin interrupciones no hay nada que bloquear, y nunca se duerme
void hal_cpu_disable_irqs (void) {}
void hal_cpu_enable_irqs (void) {}
void hal_cpu_enable_irqs_and_sleep (void) {}

}
