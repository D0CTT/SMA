
#include "spi-master-v1.h"
#include <xc.h>


void spi_init(void)
{
    // Configurar DATA y CLOCK como salidas
    TRISBbits.TRISB1 = 0;
    TRISBbits.TRISB2 = 0;

    // Estado inicial
    spi_clk = 0;
    spi_dat_out = 0;
}

void spi_write_read(unsigned char one_byte)
{
    unsigned char x;
    
    
    for(x = 0; x < 8; x++)
    {
        spi_dat_out = (one_byte >> (7-x)) & 0x01;
        //__delay_us(5);
        spi_clk = 1;
        //__delay_us(10);
        spi_clk = 0;
        //__delay_us(10);
    }
    
}
