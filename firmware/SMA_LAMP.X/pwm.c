#include "pwm.h"

void PWM_Init(void)
{
    // Deshabilitar temporalmente la salida PWM
    TRISCbits.TRISC2 = 1;

    // Frecuencia PWM aproximada de 25 kHz
    PR2 = 73;

    // Iniciar con ventilador apagado (0%)
    CCPR1L = 0;

    // Configurar CCP1 en modo PWM
    CCP1CON = 0b00001100;

    // Limpiar bandera de Timer2
    PIR1bits.TMR2IF = 0;

    // Encender Timer2 con prescaler 1:1
    T2CON = 0b00000100;

    // Esperar al primer periodo PWM
    while (PIR1bits.TMR2IF == 0);

    // Habilitar salida PWM en RC2
    TRISCbits.TRISC2 = 0;
}

void PWM_SetDuty(unsigned char porcentaje)
{
    unsigned int duty;

    // Limitar el porcentaje
    if (porcentaje > 100)
    {
        porcentaje = 100;
    }

    // Convertir porcentaje a valor PWM
    duty = ((unsigned int)porcentaje * 4 *
            (PR2 + 1)) / 100;

    // Guardar los 8 bits superiores
    CCPR1L = (unsigned char)(duty >> 2);

    // Guardar los 2 bits inferiores
    CCP1CONbits.DC1B0 = duty & 0x01;
    CCP1CONbits.DC1B1 = (duty >> 1) & 0x01;
}
