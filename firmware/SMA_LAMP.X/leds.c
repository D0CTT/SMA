#include "leds.h"
#include "spi-master-v1.h"


void LED_Enviar(unsigned char rojo,
                unsigned char verde,
                unsigned char azul,
                unsigned char brillo,
                unsigned char cantidad)
{
    unsigned char i;

    if (cantidad == 0)
    {
        return;
    }

    if (brillo > 31)
    {
        brillo = 31;
    }

    // Trama de inicio
    for (i = 0; i < 4; i++)
    {
        spi_write_read(0x00);
    }

    // Enviar el mismo color a cada LED
    for (i = 0; i < cantidad; i++)
    {
        spi_write_read(0xE0 | brillo);
        spi_write_read(azul);
        spi_write_read(verde);
        spi_write_read(rojo);
    }

    // Trama de cierre
    for (i = 0; i < 4; i++)
    {
        spi_write_read(0xFF);
    }
}

