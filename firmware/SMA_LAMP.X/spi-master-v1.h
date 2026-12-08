/* 
 * File:   spi-master-v1.h
 * Author: norberto
 *
 * Created on 12 de julio de 2022, 11:15
 */

#ifndef SPI_MASTER_V1_H
#define	SPI_MASTER_V1_H

#define spi_clk PORTBbits.RB2
#define spi_dat_out PORTBbits.RB1

void spi_init(void);
void spi_write_read(unsigned char one_byte);

#endif	/* SPI_MASTER_V1_H */

