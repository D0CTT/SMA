#include <xc.h>
#include "sma_config.h"
#include "adc.h"

#define ADC_TIMEOUT 1000U   /* iteraciones; la conversión dura 11 TAD ~ 48 us */

void adc_init(void)
{
    ANSEL  = (1u << SMA_ADC_CANAL_RUIDO) | (1u << SMA_ADC_CANAL_TEMPERATURA)
           | (1u << SMA_ADC_CANAL_HUMEDAD);
    ANSELH = 0x00;
    TRISA |= (uint8_t)ANSEL;

    ADCON1bits.ADFM  = 1;   /* justificado a la derecha */
    ADCON1bits.VCFG1 = 0;   /* Vref- = VSS */
    ADCON1bits.VCFG0 = 0;   /* Vref+ = VDD */
    ADCON0bits.ADCS  = 0b10; /* FOSC/32 -> TAD = 4,34 us (>= 1,6 us) */
    ADCON0bits.CHS   = SMA_ADC_CANAL_RUIDO;
    ADCON0bits.ADON  = 1;
}

uint8_t adc_leer(uint8_t canal, uint16_t *valor)
{
    uint16_t espera = ADC_TIMEOUT;

    if (canal > 13 || (canal > 4 && canal < 8))   /* el 886 tiene AN0-AN4 y AN8-AN13 */
        return 0;

    ADCON0bits.CHS = canal;
    __delay_us(20);          /* adquisición: > TACQ del datasheet con margen */
    ADCON0bits.GO_nDONE = 1;
    while (ADCON0bits.GO_nDONE && --espera)
        ;
    if (ADCON0bits.GO_nDONE)
        return 0;

    *valor = ((uint16_t)ADRESH << 8) | ADRESL;
    return 1;
}
