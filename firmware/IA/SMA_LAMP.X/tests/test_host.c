/* Pruebas de host: gcc -Iinclude -o /tmp/test tests/test_host.c src/protocolo.c src/sensores.c */
#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include "protocolo.h"
#include "actuadores.h"
#include "sensores.h"
#include "uart.h"
#include "adc.h"
#include "i2c.h"
static unsigned recibidos_fan,recibidos_led;
static uint8_t ultimo_fan,ultimo_brillo;
static uint8_t ultimo_tx[16],ultimo_tx_n;
static uint8_t adc_stub;
bool actuadores_solicitar_ventilador(uint8_t v) {
    if(v>100)return false;
    ++recibidos_fan;ultimo_fan=v;return true;
}
bool actuadores_solicitar_leds(uint8_t r,uint8_t g,uint8_t b,uint8_t brillo) {
    (void)r;(void)g;(void)b;
    if(brillo>31)return false;
    ++recibidos_led;ultimo_brillo=brillo;return true;
}
bool uart_tx_push_packet(const uint8_t *p,uint8_t n) {
    unsigned i;assert(n<=sizeof ultimo_tx);
    for(i=0;i<n;i++)ultimo_tx[i]=p[i];
    ultimo_tx_n=n;return true;
}
void adc_init(void) {}
bool adc_leer(uint8_t ch,uint16_t *v) {(void)ch;*v=adc_stub;return true;}
void i2c_init(void) {}
bool i2c_write_command(uint8_t addr,uint8_t cmd) {(void)addr;(void)cmd;return false;}
bool i2c_read_bytes(uint8_t addr,uint8_t *out,uint8_t n) {(void)addr;(void)out;(void)n;return false;}
static void feed(const uint8_t *p,unsigned n,uint16_t tick) {
    unsigned i;for(i=0;i<n;++i)protocolo_feed(p[i],tick);
}
int main(void) {
    const uint8_t ventilador_ok[]={0xAA,1,0x04,75,0,0};
    const uint8_t leds_ok[]={0xAA,4,0x05,10,20,30,16,0,0};
    const uint8_t leds_bad[]={0xAA,4,0x05,10,20,30,32,0,0};
    const uint8_t crc_bad[]={0xAA,1,0x04,15,0,1};
    const uint8_t largo_bad[]={0xAA,4,0x04,75,0,0};
    const uint8_t incompleta[]={0xAA,1,0x04};
    uint8_t dato=2;
    unsigned fan0,led0;
    protocolo_init();
    feed(ventilador_ok,sizeof ventilador_ok,1);
    assert(recibidos_fan==1&&ultimo_fan==75);
    feed(leds_ok,sizeof leds_ok,2);
    assert(recibidos_led==1&&ultimo_brillo==16);
    fan0=recibidos_fan;led0=recibidos_led;
    feed(leds_bad,sizeof leds_bad,3);
    feed(crc_bad,sizeof crc_bad,4);
    feed(largo_bad,sizeof largo_bad,5);
    assert(recibidos_fan==fan0&&recibidos_led==led0);
    feed(incompleta,sizeof incompleta,6);
    protocolo_check_timeout(20); /* >10 ticks: timeout */
    assert(protocolo_tramas_invalidas()>=4);
    feed(ventilador_ok,sizeof ventilador_ok,21);
    assert(recibidos_fan==fan0+1);
    assert(protocolo_enviar(0x00,&dato,1));
    assert(ultimo_tx_n==6);
    assert(ultimo_tx[0]==0xAA&&ultimo_tx[1]==1&&ultimo_tx[2]==0);
    assert(ultimo_tx[3]==2&&ultimo_tx[4]==0&&ultimo_tx[5]==0);
    assert(sensores_clasificar_ruido(0)==0);
    assert(sensores_clasificar_ruido(400)==0);
    assert(sensores_clasificar_ruido(401)==1);
    assert(sensores_clasificar_ruido(900)==1);
    assert(sensores_clasificar_ruido(901)==2);
    assert(sensores_clasificar_ruido(1023)==2);
    sensores_init();adc_stub=200;sensores_muestrear_ruido();
    adc_stub=255;sensores_muestrear_ruido(); /* tiny ADC stub caps at 255; remains low */
    assert(sensores_cerrar_segundo_ruido()==0);
    assert(sensores_cerrar_segundo_ruido()==0);
    puts("OK: parser, longitud provisional, CRC 0x0000, timeout y umbrales ruido");
    return 0;
}
