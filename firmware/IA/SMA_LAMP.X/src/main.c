#include <xc.h>
#include <stdint.h>
#include "sma_config.h"
#include "temporizacion.h"
#include "uart.h"
#include "protocolo.h"
#include "sensores.h"
#include "actuadores.h"
#include "eeprom_config.h"
/* Configuracion de referencia basada en las practicas PIC16F886.
   IMPORTANTE: cristal FISICO debe ser 7.3728 MHz y MCLR/ICSP funcional. */
#pragma config FOSC = HS
#pragma config WDTE = OFF
#pragma config PWRTE = ON
#pragma config MCLRE = ON
#pragma config CP = OFF
#pragma config CPD = OFF
#pragma config BOREN = OFF
#pragma config IESO = OFF
#pragma config FCMEN = OFF
#pragma config LVP = OFF
#pragma config BOR4V = BOR21V
#pragma config WRT = OFF

static bool send16(uint8_t cmd,uint16_t v) {
    uint8_t d[2];
    d[0]=(uint8_t)(v>>8);d[1]=(uint8_t)v;
    return protocolo_enviar(cmd,d,2u);
}
static void transmitir_mediciones(const mediciones_t *m) {
    uint8_t d;
    /* Cada sensor tiene su propia trama; lecturas fallidas no se falsean. */
    if(m->validos&SENSOR_LUX_VALIDO) (void)send16(0x01u,m->lux);
    if(m->validos&SENSOR_CO2_VALIDO) (void)send16(0x02u,m->co2_ppm);
    if(m->validos&SENSOR_HUM_VALIDO) (void)send16(0x03u,m->humedad_pct);
    if(m->validos&SENSOR_TEMP_VALIDO) {
        d=m->temperatura_c;
        (void)protocolo_enviar(0x06u,&d,1u);
    }
}
void main(void) {
    configuracion_t cfg,snap;
    mediciones_t m;
    uint8_t b,n,d,evento;
    uint16_t proximo_intento_eeprom=0u,ahora;
    /* Inicializar pines a modo seguro, de entrada; cada driver fija los suyos. */
    INTCONbits.GIE=0;INTCONbits.PEIE=0;
    TRISA=0xFFu;TRISB=0xFFu;TRISC=0xFFu;
    ANSEL=0u;ANSELH=0u;
    OSCCONbits.SCS=0; /* reloj externo segun FOSC=HS */
    (void)configuracion_cargar(&cfg); /* si invalida, usa valores por defecto */
    actuadores_init();actuadores_aplicar_inicio(&cfg);
    sensores_init();
    protocolo_init();
    uart_init();
    temporizacion_init();
    INTCONbits.PEIE=1;INTCONbits.GIE=1;
    for(;;) {
        if(temporizacion_tomar_ruido())sensores_muestrear_ruido();
        if(temporizacion_tomar_segundo()) {
            d=sensores_cerrar_segundo_ruido();
            (void)protocolo_enviar(0x00u,&d,1u);
        }
        if(temporizacion_tomar_5s()) {
            sensores_muestrear_cinco_segundos(&m);
            transmitir_mediciones(&m);
        }
        /* Siguiente evento RX: acceso atomico conjunto a error + byte.
           Un error invalida la trama; no mezclar cola antigua y nueva. */
        protocolo_check_timeout(temporizacion_ticks5ms());
        for(n=0;n<8u;++n) {
            evento=uart_rx_event(&b);
            if(evento==0u)break;
            if(evento==2u)protocolo_reset();
            else protocolo_feed(b,temporizacion_ticks5ms());
        }
        actuadores_procesar_pendientes();
        ahora=temporizacion_ticks5ms();
        if(actuadores_config_modificada() &&
           (int16_t)(ahora-proximo_intento_eeprom)>=0) {
            actuadores_leer_configuracion(&snap);
            if(configuracion_guardar(&snap))actuadores_confirmar_guardado(&snap);
            /* Si falla, reintentar como mucho cada 1 segundo nominal. */
            proximo_intento_eeprom=(uint16_t)(temporizacion_ticks5ms()+200u);
        }
        /* UART TX se realiza sin bloqueo en la ISR cuando haya datos. */
    }
}
