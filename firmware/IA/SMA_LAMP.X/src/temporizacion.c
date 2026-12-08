#include <xc.h>
#include "temporizacion.h"
/* tick 5ms nominal: Fosc/4=1.8432 MHz; TMR0 144 * 64=9216 ciclos =5ms.
   El overhead ISR y los 2 ciclos de inhibicion al escribir TMR0
   introducen error. Calibrar con osciloscopio si se necesita exactitud. */
static volatile uint16_t t5;
static volatile uint16_t c5s;
static volatile uint8_t c1s, c10;
static volatile uint8_t pending_10, pending_1s, pending_5s;

void temporizacion_init(void) {
    OPTION_REGbits.T0CS=0; OPTION_REGbits.PSA=0; OPTION_REGbits.PS=0b101;
    t5=0; c5s=0; c1s=0; c10=0;
    pending_10=0; pending_1s=0; pending_5s=0;
    TMR0=112; INTCONbits.T0IF=0; INTCONbits.T0IE=1;
}
void temporizacion_isr_tick(void) {
    TMR0=112;
    INTCONbits.T0IF=0;
    ++t5;
    if (++c10>=2u) {
        c10=0;
        if(pending_10!=255u) ++pending_10;
    }
    if (++c1s>=200u) {
        c1s=0;
        if(pending_1s!=255u) ++pending_1s;
    }
    if (++c5s>=1000u) {
        c5s=0;
        if(pending_5s!=255u) ++pending_5s;
    }
}
/* Proteccion atomica: preservar si GIE ya estaba deshabilitado. */
static bool tomar(volatile uint8_t *p) {
    uint8_t old=INTCONbits.GIE;
    bool found;
    INTCONbits.GIE=0;
    found=(*p!=0u);
    if(found) --(*p);
    INTCONbits.GIE=old;
    return found;
}
bool temporizacion_tomar_ruido(void) {return tomar(&pending_10);}
bool temporizacion_tomar_segundo(void) {return tomar(&pending_1s);}
bool temporizacion_tomar_5s(void) {return tomar(&pending_5s);}
uint16_t temporizacion_ticks5ms(void) {
    uint16_t snap;
    uint8_t old=INTCONbits.GIE;
    INTCONbits.GIE=0;
    snap=t5;
    INTCONbits.GIE=old;
    return snap;
}
