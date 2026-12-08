#ifndef I2C_H
#define I2C_H

#include <stdint.h>

/*
 * Transacciones completas sobre i2c-v2. dir = dirección de 7 bits.
 * Todas devuelven 1 si hubo ACK en cada byte y el bus quedó bien; si no,
 * recuperan el MSSP y devuelven 0.
 */

/* Lee n bytes sin escribir antes ningún registro (iAQ-Core). */
uint8_t i2c_leer_bytes(uint8_t dir, uint8_t *buf, uint8_t n);

/* Registro de 16 bits, orden bajo-alto (VEML7700). */
uint8_t i2c_escribir_reg16(uint8_t dir, uint8_t reg, uint16_t valor);
uint8_t i2c_leer_reg16(uint8_t dir, uint8_t reg, uint16_t *valor);

#endif /* I2C_H */
