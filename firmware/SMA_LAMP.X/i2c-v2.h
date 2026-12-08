/*
 * File:   i2c-v2.h
 * Author: norberto
 *
 * Created on 29 de junio de 2022, 11:43
 *
 * Adaptación SMA_LAMP (Biao): añadidos i2c_init, i2c_bus_ok, i2c_recover y
 * macros i2c_ack/i2c_nack movidas aquí. Las 5 funciones originales mantienen
 * su firma. Original intacto en CodigoProfe/.
 */

#ifndef I2C_V2_H
#define	I2C_V2_H

#define i2c_ack 1
#define i2c_nack 0

void i2c_init(void);

void i2c_start(void);

void i2c_stop(void);

void i2c_rstart(void);

unsigned char i2c_write(unsigned char I2C_data);

// master_ack = 1 => acknowledge. master_ack = 0 => not acknowledge
// Master must start (or restart) comunications first and send
// address with the lower bit set.
unsigned char i2c_read(char master_ack);

// 1 si no ha habido timeout ni colisión desde el último i2c_recover().
unsigned char i2c_bus_ok(void);

// Reinicia el MSSP y borra el error.
void i2c_recover(void);

#endif	/* I2C_V2_H */
