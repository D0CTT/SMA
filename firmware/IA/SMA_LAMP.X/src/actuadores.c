#include "actuadores.h"
#include "pwm.h"
#include "sk9822.h"
static configuracion_t vigente,pet_led;
static uint8_t pet_fan;
static bool led_pendiente,fan_pendiente,modificada;
static bool iguales(const configuracion_t *a,const configuracion_t *b) {
    return a->r==b->r&&a->g==b->g&&a->b==b->b&&a->brillo==b->brillo&&a->ventilador==b->ventilador;
}
void actuadores_init(void) {
    pwm_init();sk9822_init();
    vigente.r=255;vigente.g=255;vigente.b=255;vigente.brillo=16;vigente.ventilador=0;
    led_pendiente=false;fan_pendiente=false;modificada=false;
}
void actuadores_aplicar_inicio(const configuracion_t *cfg) {
    if(cfg->brillo>31u || cfg->ventilador>100u)return;
    vigente=*cfg;
    sk9822_color(vigente.r,vigente.g,vigente.b,vigente.brillo);
    pwm_ajustar_porcentaje(vigente.ventilador);
    modificada=false;
}
bool actuadores_solicitar_ventilador(uint8_t p) {
    if(p>100u)return false;
    pet_fan=p;fan_pendiente=true;return true;
}
bool actuadores_solicitar_leds(uint8_t r,uint8_t g,uint8_t b,uint8_t brillo) {
    if(brillo>31u)return false;
    pet_led.r=r;pet_led.g=g;pet_led.b=b;pet_led.brillo=brillo;
    led_pendiente=true;return true;
}
void actuadores_procesar_pendientes(void) {
    if(led_pendiente) {
        if(pet_led.r!=vigente.r || pet_led.g!=vigente.g || pet_led.b!=vigente.b || pet_led.brillo!=vigente.brillo) {
            sk9822_color(pet_led.r,pet_led.g,pet_led.b,pet_led.brillo);
            vigente.r=pet_led.r;vigente.g=pet_led.g;vigente.b=pet_led.b;vigente.brillo=pet_led.brillo;
            modificada=true;
        }
        led_pendiente=false;
    }
    if(fan_pendiente) {
        if(pet_fan!=vigente.ventilador) {
            pwm_ajustar_porcentaje(pet_fan);
            vigente.ventilador=pet_fan;modificada=true;
        }
        fan_pendiente=false;
    }
}
void actuadores_leer_configuracion(configuracion_t *c) {*c=vigente;}
bool actuadores_config_modificada(void) {return modificada;}
void actuadores_confirmar_guardado(const configuracion_t *c) {
    if(iguales(&vigente,c))modificada=false;
}
