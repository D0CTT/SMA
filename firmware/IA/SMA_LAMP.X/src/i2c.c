/* Operaciones I2C para sensores construidas SOBRE i2c-v2.c de practicas.
   Todos los pasos de START, ACK, datos y STOP usan la API original. */
#include <stdint.h>
#include <stdbool.h>
#include "i2c.h"
#include "i2c-v2.h"
static bool finalizar(bool ok) {
    if(i2c_bus_ok())i2c_stop();
    if(!i2c_bus_ok())ok=false;
    if(!ok)i2c_recover();
    return ok;
}
bool i2c_write_command(uint8_t addr7,uint8_t cmd) {
    bool ok;
    i2c_start();
    ok=(i2c_bus_ok()!=0u);
    if(ok)ok=(i2c_write((uint8_t)(addr7<<1))!=0u);
    if(ok)ok=(i2c_write(cmd)!=0u);
    return finalizar(ok);
}
bool i2c_read_bytes(uint8_t addr7,uint8_t *dest,uint8_t n) {
    bool ok;
    uint8_t i;
    if(dest==0 || n==0u)return false;
    i2c_start();
    ok=(i2c_bus_ok()!=0u);
    if(ok)ok=(i2c_write((uint8_t)((addr7<<1)|1u))!=0u);
    for(i=0;ok && i<n;++i) {
        dest[i]=i2c_read((char)((i+1u<n)?i2c_ack:i2c_nack));
        ok=(i2c_bus_ok()!=0u);
    }
    return finalizar(ok);
}
bool i2c_write_reg16_le(uint8_t addr7,uint8_t reg,uint16_t value) {
    bool ok;
    i2c_start();
    ok=(i2c_bus_ok()!=0u);
    if(ok)ok=(i2c_write((uint8_t)(addr7<<1))!=0u);
    if(ok)ok=(i2c_write(reg)!=0u);
    if(ok)ok=(i2c_write((uint8_t)value)!=0u);
    if(ok)ok=(i2c_write((uint8_t)(value>>8))!=0u);
    return finalizar(ok);
}
bool i2c_read_reg16_le(uint8_t addr7,uint8_t reg,uint16_t *value) {
    bool ok;
    uint8_t lo=0u,hi=0u;
    if(value==0)return false;
    i2c_start();
    ok=(i2c_bus_ok()!=0u);
    if(ok)ok=(i2c_write((uint8_t)(addr7<<1))!=0u);
    if(ok)ok=(i2c_write(reg)!=0u);
    if(ok) {i2c_rstart();ok=(i2c_bus_ok()!=0u);}
    if(ok)ok=(i2c_write((uint8_t)((addr7<<1)|1u))!=0u);
    if(ok) {lo=i2c_read(i2c_ack);ok=(i2c_bus_ok()!=0u);}
    if(ok) {hi=i2c_read(i2c_nack);ok=(i2c_bus_ok()!=0u);}
    ok=finalizar(ok);
    if(ok)*value=(uint16_t)(((uint16_t)hi<<8)|lo);
    return ok;
}
