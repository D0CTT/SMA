#include "timer0.h"

volatile unsigned char aviso_10ms = 0;
volatile unsigned char aviso_1s = 0;
volatile unsigned char aviso_5s = 0;

static unsigned char contador_5ms = 0;
static unsigned char contador_10ms = 0;
static unsigned char contador_segundos = 0;

void Timer0_Init(void)
{
    // Utilizar el reloj interno del PIC
    OPTION_REGbits.T0CS = 0;

    // Asignar el prescaler a Timer0
    OPTION_REGbits.PSA = 0;

    // Prescaler 1:64
    OPTION_REGbits.PS2 = 1;
    OPTION_REGbits.PS1 = 0;
    OPTION_REGbits.PS0 = 1;

    // Cargar el valor inicial
    TMR0 = 112;

    // Limpiar bandera de interrupcion
    INTCONbits.T0IF = 0;

    // Habilitar interrupcion Timer0
    INTCONbits.T0IE = 1;
}

void Timer0_Atender(void)
{
    TMR0 = 112;
    INTCONbits.T0IF = 0;

    contador_5ms++;

    if (contador_5ms == 2)
    {
        contador_5ms = 0;
        aviso_10ms = 1;

        contador_10ms++;

        if (contador_10ms == 100)
        {
            contador_10ms = 0;
            aviso_1s = 1;

            contador_segundos++;

            if (contador_segundos == 5)
            {
                contador_segundos = 0;
                aviso_5s = 1;
            }
        }
    }
}
