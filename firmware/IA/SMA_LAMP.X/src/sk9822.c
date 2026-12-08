#include <xc.h>
#include "sma_config.h"
#include "sk9822.h"
#include "spi-master-v1.h"
/* Cada byte SK9822 usa spi_write_read() de la practica adaptada.
   Control por dos GPIO RB0/DATA y RB1/CLK, sin MISO. */
static void octeto(uint8_t b) {(void)spi_write_read((char)b);}
void sk9822_init(void) {
    TRISBbits.TRISB0=0;
    TRISBbits.TRISB1=0;
    spi_dat_out=0;spi_clk=0;
}
void sk9822_color(uint8_t r,uint8_t g,uint8_t b,uint8_t brillo) {
    uint8_t i,fin;
    if(brillo>31u)return;
    for(i=0u;i<4u;++i)octeto(0u); /* 32 bits START */
    for(i=0u;i<SMA_LED_COUNT;++i) {
        octeto((uint8_t)(0xE0u|brillo));
        octeto(b);octeto(g);octeto(r);
    }
    fin=(uint8_t)((SMA_LED_COUNT+15u)/16u);
    if(fin<4u)fin=4u;
    for(i=0u;i<fin;++i)octeto(0xFFu); /* fin conservador */
}
