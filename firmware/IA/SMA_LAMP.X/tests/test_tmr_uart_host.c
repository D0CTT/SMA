/* Mock de registros: valida la logica C pero NO el hardware real. */
#include <xc.h>
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "temporizacion.h"
#include "uart.h"
int main(void) {
    unsigned i;
    uint8_t b,packet[]={0xAA,1,4,75,0,0};
    INTCONbits.GIE=1;
    temporizacion_init();
    assert(!temporizacion_tomar_ruido());
    temporizacion_isr_tick();
    assert(!temporizacion_tomar_ruido());
    temporizacion_isr_tick();
    assert(temporizacion_tomar_ruido());
    assert(!temporizacion_tomar_ruido());
    for(i=2;i<1000;i++) temporizacion_isr_tick();
    assert(temporizacion_tomar_segundo());
    assert(temporizacion_tomar_5s());
    assert(temporizacion_ticks5ms()==1000u);
    uart_init();
    assert(SPBRG==47);
    RCREG=0xAA;uart_isr_rx();
    assert(uart_rx_event(&b)==1 && b==0xAA);
    assert(uart_rx_event(&b)==0);
    RCREG=4;uart_isr_rx();
    RCSTAbits.FERR=1;RCREG=5;uart_isr_rx();
    RCSTAbits.FERR=0;
    assert(uart_rx_event(&b)==2); /* error prevalece; byte 4 descartado */
    RCREG=9;uart_isr_rx();
    assert(uart_rx_event(&b)==1 && b==9);
    assert(uart_tx_push_packet(packet,sizeof(packet)));
    for(i=0;i<sizeof(packet);i++){
        uart_isr_tx();assert(TXREG==packet[i]);
    }
    uart_isr_tx();assert(PIE1bits.TXIE==0);
    puts("OK: Timer0 tick/counters, UART 9600, RX errores y TX anillo");
    return 0;
}
