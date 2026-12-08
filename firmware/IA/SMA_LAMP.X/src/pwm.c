#include <xc.h>
#include "pwm.h"
/* F=7372800/(4*74*1)=24908.108 Hz, RC2/CCP1. */
void pwm_init(void) {
    TRISCbits.TRISC2=1; /* desactivar salida mientras se configura */
    PR2=73u;
    CCP1CON=0x0Cu; /* PWM, canal P1A para CCP1 en modo sencillo */
    CCPR1L=0u;CCP1CONbits.DC1B=0u;
    T2CONbits.T2CKPS=0; /* divisor 1:1 */
    T2CONbits.TMR2ON=1;
    TRISCbits.TRISC2=0;
}
void pwm_ajustar_porcentaje(uint8_t p) {
    uint16_t dc;
    if(p>100u)p=100u;
    dc=(uint16_t)(((uint32_t)p * (4u*(73u+1u)) + 50u)/100u);
    CCPR1L=(uint8_t)(dc>>2);
    CCP1CONbits.DC1B=(uint8_t)(dc & 0x03u);
}
