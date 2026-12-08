#include <xc.h>
#include "temporizacion.h"
#include "uart.h"
/* UNICA ISR DEL PROYECTO. Daniel implementa uart_isr_rx/tx. */
void __interrupt() sma_isr(void) {
    if(INTCONbits.T0IF && INTCONbits.T0IE) temporizacion_isr_tick();
    if(PIR1bits.RCIF && PIE1bits.RCIE) uart_isr_rx();
    if(PIR1bits.TXIF && PIE1bits.TXIE) uart_isr_tx();
}
