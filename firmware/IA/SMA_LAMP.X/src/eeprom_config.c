#include <xc.h>
#include <stdint.h>
#include "eeprom_config.h"
/* EEPROM interna 8 bytes: MAGIC 0x53, VERSION 1, R,G,B,BRILLO,FAN,XOR.
   El XOR detecta errores simples; NO es CRC. */
#define EEPROM_MAGIC 0x53u
#define EEPROM_VERSION 1u
#define EEPROM_N 8u
static uint8_t read_byte(uint8_t addr) {
    EEADR=addr;
    EECON1bits.EEPGD = 0;
    EECON1bits.RD=1;
    return EEDATA;
}
static bool eeprom_esperar_lista(void) {
    uint16_t restante=60000u;
    while(EECON1bits.WR) {
        if(--restante==0u)return false;
    }
    return true;
}
static bool write_byte(uint8_t addr,uint8_t val) {
    uint8_t gie;
    if(!eeprom_esperar_lista())return false;
    if(read_byte(addr)==val)return true;
    EEADR=addr;EEDATA=val;
    EECON1bits.EEPGD = 0;
    EECON1bits.WREN=1;
    gie=INTCONbits.GIE;INTCONbits.GIE=0;
    EECON2=0x55;EECON2=0xAA;EECON1bits.WR=1;
    INTCONbits.GIE=gie;
    if(!eeprom_esperar_lista()) {EECON1bits.WREN=0;return false;}
    EECON1bits.WREN=0;
    return read_byte(addr)==val;
}
void configuracion_defecto(configuracion_t *c) {
    c->r=255;c->g=255;c->b=255;c->brillo=16;c->ventilador=0;
}
static uint8_t xor7(const uint8_t *d) {
    uint8_t i,x=0;
    for(i=0;i<7u;++i)x^=d[i];
    return x;
}
bool configuracion_cargar(configuracion_t *c) {
    uint8_t d[EEPROM_N],i;
    for(i=0;i<EEPROM_N;++i)d[i]=read_byte(i);
    if(d[0]!=EEPROM_MAGIC||d[1]!=EEPROM_VERSION||d[7]!=xor7(d)||d[5]>31u||d[6]>100u) {
        configuracion_defecto(c);return false;
    }
    c->r=d[2];c->g=d[3];c->b=d[4];c->brillo=d[5];c->ventilador=d[6];
    return true;
}
bool configuracion_guardar(const configuracion_t *c) {
    uint8_t d[EEPROM_N],i;
    if(c->brillo>31u||c->ventilador>100u)return false;
    d[0]=EEPROM_MAGIC;d[1]=EEPROM_VERSION;
    d[2]=c->r;d[3]=c->g;d[4]=c->b;d[5]=c->brillo;d[6]=c->ventilador;
    d[7]=xor7(d);
    /* Invalidar PRIMERO: un corte durante escritura no recupera datos
       mezclados como si fueran validos. El MAGIC se confirma el ultimo. */
    if(!write_byte(0u,0u))return false;
    for(i=1u;i<EEPROM_N;++i) if(!write_byte(i,d[i]))return false;
    if(!write_byte(0u,d[0]))return false;
    for(i=0u;i<EEPROM_N;++i)if(read_byte(i)!=d[i])return false;
    return true;
}
