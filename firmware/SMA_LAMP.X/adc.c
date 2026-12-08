#define _XTAL_FREQ 7372800UL
#include <xc.h>
#include "adc.h"

void ADC_Init(void)
{
    // Configurar AN0 como entrada analogica
    TRISAbits.TRISA0 = 1;
    ANSELbits.ANS0 = 1;
    
    TRISAbits.TRISA1 = 1;
    TRISAbits.TRISA2 = 1;

    ANSELbits.ANS1 = 1;
    ANSELbits.ANS2 = 1;
    // Resultado de 10 bits justificado a la derecha
    // Referencias: VDD (5V) y VSS (0V)
    ADCON1 = 0b10000000;

    // Reloj ADC = FOSC/32
    // Seleccionar AN0 y activar ADC
    ADCON0 = 0b10000001;
    ANSELH = 0x00;
}


unsigned int ADC_Leer(unsigned char canal)
{
    unsigned int resultado;
    unsigned int espera = 1000;

    // Comprobar canal
    if (canal > 2)
    {
        return ADC_ERROR;
    }

    // Seleccionar canal
    ADCON0bits.CHS = canal;

    // Tiempo de adquisicion
    __delay_us(20);

    // Iniciar conversion
    ADCON0bits.GO = 1;

    // Esperar con limite
    while (ADCON0bits.GO && espera > 0)
    {
        espera--;
    }

    // Comprobar si hubo error
    if (ADCON0bits.GO)
    {
        ADCON0bits.GO = 0;
        return ADC_ERROR;
    }

    // Obtener resultado de 10 bits
    resultado = ((unsigned int)ADRESH << 8) | ADRESL;

    return resultado;
}



