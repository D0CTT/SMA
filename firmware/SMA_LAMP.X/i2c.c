#include "i2c-v2.h"
#include "i2c.h"

#define DIR_ESCRITURA(d) ((uint8_t)((d) << 1))
#define DIR_LECTURA(d)   ((uint8_t)(((d) << 1) | 1u))

/* STOP si el bus responde; si no, recuperación. */
static uint8_t terminar(uint8_t ok)
{
    if (i2c_bus_ok())
        i2c_stop();
    if (!i2c_bus_ok()) {
        i2c_recover();
        return 0;
    }
    return ok;
}

uint8_t i2c_leer_bytes(uint8_t dir, uint8_t *buf, uint8_t n)
{
    uint8_t ok, i;

    i2c_start();
    ok = i2c_write(DIR_LECTURA(dir));
    for (i = 0; ok && i < n; i++)
        buf[i] = i2c_read((char)(i + 1u < n ? i2c_ack : i2c_nack));
    return terminar(ok);
}

uint8_t i2c_escribir_reg16(uint8_t dir, uint8_t reg, uint16_t valor)
{
    uint8_t ok;

    i2c_start();
    ok = i2c_write(DIR_ESCRITURA(dir))
      && i2c_write(reg)
      && i2c_write((uint8_t)valor)
      && i2c_write((uint8_t)(valor >> 8));
    return terminar(ok);
}

uint8_t i2c_leer_reg16(uint8_t dir, uint8_t reg, uint16_t *valor)
{
    uint8_t ok, lo = 0, hi = 0;

    i2c_start();
    ok = i2c_write(DIR_ESCRITURA(dir)) && i2c_write(reg);
    if (ok) {
        i2c_rstart();
        ok = i2c_write(DIR_LECTURA(dir));
    }
    if (ok) {
        lo = i2c_read(i2c_ack);
        hi = i2c_read(i2c_nack);
    }
    ok = terminar(ok);
    if (ok)
        *valor = ((uint16_t)hi << 8) | lo;
    return ok;
}
