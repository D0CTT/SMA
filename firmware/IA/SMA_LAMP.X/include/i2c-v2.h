/* Adaptacion de la libreria docente i2c-v2.h (Norberto, 2022).
   Se mantienen los nombres y semantica de las rutinas base. */
#ifndef I2C_V2_H
#define I2C_V2_H
#include <stdint.h>
#define i2c_ack 1
#define i2c_nack 0
void i2c_init(void);
void i2c_start(void);
void i2c_stop(void);
void i2c_rstart(void);
unsigned char i2c_write(unsigned char I2C_data);
unsigned char i2c_read(char master_ack);
/* Extensiones para no bloquear el bucle si no responde un esclavo. */
unsigned char i2c_bus_ok(void);
void i2c_recover(void);
#endif
