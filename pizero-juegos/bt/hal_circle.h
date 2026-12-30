//
// Lo que BTstack necesita de la Pi: encender el chip Bluetooth y hablarle por UART0.
//
#ifndef _hal_circle_h
#define _hal_circle_h

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void hal_bt_encender (void);
void hal_bt_direccion (uint8_t *pAddr);		// 6 bytes, la misma que usa Raspberry Pi OS
int hal_uart_poll (void);			// 1 si terminó un envío o una recepción
void hal_uart_usar_irq (void);			// que el puerto avise por interrupción
void hal_uart_estado (unsigned *pTx, unsigned *pRx, unsigned *pErr, int *pCTS);

#ifdef __cplusplus
}
#endif

#endif
