/* Adaptacion de spi-master-v1.h (Norberto, 2022).
 * Conservar spi_write_read(); mapear GPIO segun placa real.
 * SK9822 transmite solo DATA/CLOCK: MISO no se conecta. */
#ifndef SPI_MASTER_V1_H
#define SPI_MASTER_V1_H
#include <xc.h>
#define spi_clk PORTBbits.RB1
#define spi_dat_out PORTBbits.RB0
#define spi_dat_in 0u
char spi_write_read(char one_byte);
#endif
