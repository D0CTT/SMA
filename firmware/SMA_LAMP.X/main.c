/* 
 * File:   main.c
 * Author: Daniel Alonso Hernandez Gallardo
 *
 * Created on December 7, 2026, 8:11 PM
 */

#include <stdio.h>
#include "uart.h"
#include "protocolo.h"
#include "timer0.h"
#include "adc.h"
#include "i2c-v2.h"
#include "sensores.h"
#include "pwm.h"
#include "spi-master-v1.h"
#include "leds.h"
#include "configuracion.h"
/*
 * 
 */
// CONFIG1
#pragma config FOSC = HS        // Oscillator Selection bits (HS oscillator: High-speed crystal/resonator on RA6/OSC2/CLKOUT and RA7/OSC1/CLKIN)
#pragma config WDTE = OFF       // Watchdog Timer Enable bit (WDT disabled and can be enabled by SWDTEN bit of the WDTCON register)
#pragma config PWRTE = ON       // Power-up Timer Enable bit (PWRT enabled)
#pragma config MCLRE = ON       // RE3/MCLR pin function select bit (RE3/MCLR pin function is MCLR)
#pragma config CP = OFF         // Code Protection bit (Program memory code protection is disabled)
#pragma config CPD = OFF        // Data Code Protection bit (Data memory code protection is disabled)
#pragma config BOREN = OFF      // Brown Out Reset Selection bits (BOR disabled)
#pragma config IESO = OFF       // Internal External Switchover bit (Internal/External Switchover mode is disabled)
#pragma config FCMEN = OFF      // Fail-Safe Clock Monitor Enabled bit (Fail-Safe Clock Monitor is disabled)
#pragma config LVP = OFF        // Low Voltage Programming Enable bit (RB3 pin has digital I/O, HV on MCLR must be used for programming)

// CONFIG2
#pragma config BOR4V = BOR21V   // Brown-out Reset Selection bit (Brown-out Reset set to 2.1V)
#pragma config WRT = OFF        // Flash Program Memory Self Write Enable bits (Write protection off)

#define CANTIDAD_LEDS 1
volatile unsigned char ultimo_comando =0;
volatile unsigned char ultimo_dato=0;

// Ventilador
volatile unsigned char ventilador_pct = 0;

// Leds
volatile unsigned char led_rojo = 0;
volatile unsigned char led_verde = 0;
volatile unsigned char led_azul = 0;
volatile unsigned char led_brillo = 0;

//Ruido
volatile unsigned int lectura_ruido = 0;
volatile unsigned int max_ruido = 0;
volatile unsigned int ruido_ultimo_segundo = 0;
unsigned char categoria_ruido = 0;


unsigned char ClasificarRuido(unsigned int lectura)
{
    if (lectura <= 400)
    {
        return 0;
    }
    else if (lectura <= 900)
    {
        return 1;
    }
    else
    {
        return 2;
    }
}

unsigned char ManejoTemperatura(){
    unsigned int adc_temperatura;
    unsigned long temperatura_calculada;
    unsigned char temperatura=25;
    adc_temperatura = ADC_Leer(2);
    if (adc_temperatura == ADC_ERROR)
    {
        return 25;
    }
    temperatura_calculada=((unsigned long)adc_temperatura*500UL + 511UL)/1023UL;
    if(temperatura_calculada <= 150){
        temperatura = (unsigned char) temperatura_calculada;
        UART_EnviarTrama(0x06,&temperatura,1);
    }
    return temperatura;
}

void ManejoHumedad(unsigned char temperatura)
{
    unsigned int adc_humedad;
    long humedad_sensor;
    long humedad_real;
    long factor;
    unsigned char humedad;
    unsigned char datos[2];
    // Leer humedad por AN1
    adc_humedad = ADC_Leer(1);
    if (adc_humedad == ADC_ERROR)
    {
        return;
    }
    // Humedad del sensor multiplicada por 10
    humedad_sensor =
        (((long)adc_humedad * 100000L / 1023L) - 16000L) / 62L;

    // Factor de compensacion por temperatura
    factor = 105460L - 216L * temperatura;

    // Humedad real multiplicada por 10
    humedad_real = humedad_sensor * 100000L / factor;

    // Descartar valores fuera del margen permitido
    if (humedad_real < -50 || humedad_real > 1050)
    {
        return;
    }

    // Limitar la humedad entre 0 y 100%
    if (humedad_real < 0)
        humedad_real = 0;

    if (humedad_real > 1000)
        humedad_real = 1000;

    // Redondear al porcentaje entero
    humedad = (unsigned char)((humedad_real + 5) / 10);

    // Preparar los dos bytes del protocolo
    datos[0] = 0x00;
    datos[1] = humedad;

    UART_EnviarTrama(0x03, datos, 2);
}

mediciones_t ManejoLuz(){
    mediciones_t mediciones;
    unsigned char datos_luz[2];
    sensores_muestrear_cinco_segundos(&mediciones);
    if(mediciones.validos & MED_LUZ){
        datos_luz[0]=(unsigned char)(mediciones.luz_lx>>8);
        datos_luz[1] = (unsigned char)(mediciones.luz_lx & 0xFF);
        UART_EnviarTrama(0x01,datos_luz,2);
    }
    return mediciones;
}

void ManejoCO2(mediciones_t mediciones){
    unsigned char datos_co2[2];
    if (mediciones.validos & MED_ECO2)
    {
        // Lectura correcta del iAQ-Core
        datos_co2[0] = (unsigned char)(mediciones.eco2_ppm >> 8);
        datos_co2[1] = (unsigned char)(mediciones.eco2_ppm & 0xFF);
    }
    else if (mediciones.estado_co2 == IAQ_CALENTANDO)
    {
        // Sensor en calentamiento
        datos_co2[0] = 0xFF;
        datos_co2[1] = 0xFF;
    }
    else
    {
        // Lectura no disponible
        datos_co2[0] = 0xFF;
        datos_co2[1] = 0xFE;
    }

    // Enviar trama eCO2
    UART_EnviarTrama(0x02, datos_co2, 2);
}
void main(void)
{
    unsigned char dato;
    OrdenUART orden;
    unsigned char temperatura;
    mediciones_t mediciones;
    Configuracion config;
    //Para guardar nueva config
    unsigned char cambio;
    // Inicializar perifericos
    UART_Init();
    Timer0_Init();
    ADC_Init();
    i2c_init();
    sensores_init();
    PWM_Init();
    spi_init();
   // Recuperar configuracion desde EEPROM
    Configuracion_Cargar(&config);

    // Recuperar ventilador
    ventilador_pct = config.ventilador;
    PWM_SetDuty(ventilador_pct);

    // Recuperar LEDs
    led_rojo = config.rojo;
    led_verde = config.verde;
    led_azul = config.azul;
    led_brillo = config.brillo;

    LED_Enviar(led_rojo, led_verde, led_azul,led_brillo, CANTIDAD_LEDS);

    // Habilitar interrupciones
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;

    while (1)
    {
        // Procesar UART
        if (UART_ReadByte(&dato))
        {
            if (Protocolo_RecibirByte(dato, &orden))
            {
                cambio = 0;
                ultimo_comando = orden.comando;
                ultimo_dato = orden.datos[0];

                switch (orden.comando)
                {
                    case CMD_VENTILADOR:
                        ventilador_pct = orden.datos[0];
                        PWM_SetDuty(ventilador_pct);
                        config.ventilador = ventilador_pct;
                        cambio = 1;
                        break;

                    case CMD_LEDS:
                        if (led_rojo != orden.datos[0] ||
                            led_verde != orden.datos[1] ||
                            led_azul != orden.datos[2] ||
                            led_brillo != orden.datos[3])
                        {
                            led_rojo = orden.datos[0];
                            led_verde = orden.datos[1];
                            led_azul = orden.datos[2];
                            led_brillo = orden.datos[3];
                            //Configutacion
                            config.rojo = led_rojo;
                            config.verde = led_verde;
                            config.azul = led_azul;
                            config.brillo = led_brillo;
                            LED_Enviar(led_rojo, led_verde,led_azul, led_brillo,CANTIDAD_LEDS);

                            cambio = 1;
                        }
                        break;
                }
            }
        }

        // Cada 10 ms: leer ruido
        if (aviso_10ms)
        {
            aviso_10ms = 0;

            lectura_ruido = ADC_Leer(0);

            if (lectura_ruido != ADC_ERROR && lectura_ruido > max_ruido)
            {
                max_ruido = lectura_ruido;
            }
        }

        // Cada segundo: clasificar y enviar ruido
        if (aviso_1s)
        {
            aviso_1s = 0;

            ruido_ultimo_segundo = max_ruido;
            categoria_ruido = ClasificarRuido(ruido_ultimo_segundo);
            max_ruido = 0;

            UART_EnviarTrama(0x00, &categoria_ruido, 1);
        }

        // Cada 5 segundos: sensores ambientales
        if (aviso_5s)
        {
            aviso_5s = 0;

            temperatura=ManejoTemperatura();
            ManejoHumedad(temperatura);
            mediciones=ManejoLuz();
            ManejoCO2(mediciones);
        }
        if (cambio){
            Configuracion_Guardar(&config);
            cambio =0;
        }
    }
}


