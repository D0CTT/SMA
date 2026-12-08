#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "actuadores.h"
static uint8_t last_pwm,last_brillo;
static unsigned updates_led,updates_pwm;
void pwm_init(void){}
void pwm_ajustar_porcentaje(uint8_t p){last_pwm=p;++updates_pwm;}
void sk9822_init(void){}
void sk9822_color(uint8_t r,uint8_t g,uint8_t b,uint8_t brillo){
    (void)r;(void)g;(void)b;last_brillo=brillo;++updates_led;
}
int main(void){
    configuracion_t c,origin;
    actuadores_init();
    origin.r=255;origin.g=255;origin.b=255;origin.brillo=16;origin.ventilador=0;
    actuadores_aplicar_inicio(&origin);
    assert(!actuadores_config_modificada());
    assert(!actuadores_solicitar_ventilador(101));
    assert(!actuadores_solicitar_leds(1,2,3,32));
    actuadores_procesar_pendientes();
    assert(!actuadores_config_modificada());
    assert(actuadores_solicitar_leds(10,20,30,6));
    assert(actuadores_solicitar_ventilador(50));
    actuadores_procesar_pendientes();
    assert(last_brillo==6 && last_pwm==50 && actuadores_config_modificada());
    actuadores_leer_configuracion(&c);
    assert(c.r==10 && c.g==20 && c.b==30 && c.brillo==6 && c.ventilador==50);
    actuadores_confirmar_guardado(&origin);
    assert(actuadores_config_modificada());
    actuadores_confirmar_guardado(&c);
    assert(!actuadores_config_modificada());
    puts("OK: validacion, aplicacion condicional, configuracion y confirmacion EEPROM");
    return 0;
}
