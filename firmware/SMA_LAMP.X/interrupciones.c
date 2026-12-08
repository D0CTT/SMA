#include <xc.h>
#include "uart.h"
#include "timer0.h"
void __interrupt() ISR(void)
{
    if(INTCONbits.T0IE && INTCONbits.T0IF){
        Timer0_Atender();
    }
    // Comprobar interrupcion UART RX
    if (PIE1bits.RCIE && PIR1bits.RCIF)
    {
        UART_AtenderRX();
    }
    
    if (PIE1bits.TXIE && PIR1bits.TXIF)
    {
        UART_AtenderTX();
    }

}
