#include <xc.h>
#include "sma_config.h"
#include "adc.h"
void adc_init(void) {
    ANSEL=0x07u; ANSELH=0u; /* AN0/1/2, todos los demas digitales */
    TRISAbits.TRISA0=1;TRISAbits.TRISA1=1;TRISAbits.TRISA2=1;
    ADCON1bits.ADFM=1; /* 10 bits, justificado a la derecha */
    ADCON1bits.VCFG0=0;ADCON1bits.VCFG1=0; /* VDD/VSS */
    ADCON0bits.ADCS=0b10; /* FOSC/32 -> TAD ~4.34 us */
    ADCON0bits.CHS=0;
    ADCON0bits.ADON=1;
}
bool adc_leer(uint8_t canal,uint16_t *out) {
    uint16_t lim=5000u;
    if(canal>2u)return false;
    ADCON0bits.CHS=canal;
    __delay_us(25); /* tiempo de adquisicion; confirmar impedancia del CA */
    ADCON0bits.GO=1;
    while(ADCON0bits.GO) {
        if(--lim==0u)return false;
    }
    *out=(uint16_t)(((uint16_t)ADRESH<<8)|ADRESL);
    return true;
}
