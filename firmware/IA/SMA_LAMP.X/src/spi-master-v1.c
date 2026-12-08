/* Adaptacion del algoritmo spi-master-v1.c de practicas (Norberto, 2022).
 * Mismo nombre y transferencia MSB primero, salida DATA y CLOCK.
 * Diferencias: elimina FOSC=20MHz, usa sma_config.h FOSC=7.3728MHz,
 * y pines propuestos RB0/RB1. Entrada MISO no usada por SK9822. */
#include <xc.h>
#include <stdint.h>
#include "sma_config.h"
#include "spi-master-v1.h"
char spi_write_read(char one_byte) {
    uint8_t mask;
    uint8_t answer=0u;
    for(mask=0x80u;mask!=0u;mask>>=1) {
        spi_dat_out=(((uint8_t)one_byte&mask)!=0u)?1u:0u;
        NOP();
        spi_clk=1u;
        NOP();
        answer=(uint8_t)((answer<<1)|(spi_dat_in?1u:0u));
        spi_clk=0u;
    }
    return (char)answer;
}
