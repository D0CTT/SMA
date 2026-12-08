#ifndef I2C_H
#define I2C_H
#include <stdint.h>
#include <stdbool.h>
void i2c_init(void);
bool i2c_write_command(uint8_t addr7,uint8_t comando);
bool i2c_read_bytes(uint8_t addr7,uint8_t *dest,uint8_t n);
/* Necesario para VEML7700: subdireccion y datos LE de 16 bits */
bool i2c_write_reg16_le(uint8_t addr7,uint8_t reg,uint16_t data);
bool i2c_read_reg16_le(uint8_t addr7,uint8_t reg,uint16_t *data);
#endif
