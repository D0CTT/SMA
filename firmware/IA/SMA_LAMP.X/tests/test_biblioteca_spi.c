#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <xc.h>
#include "sma_config.h"
#include "sk9822.h"
static uint8_t enviados[32];
static unsigned int n;
/* Espia la interfaz de la libreria docente, no la implementacion PIC. */
char spi_write_read(char byte) {
    assert(n<sizeof(enviados));
    enviados[n++]=(uint8_t)byte;
    return 0;
}
int main(void) {
    static const uint8_t esperado[]={0,0,0,0,0xF0,30,20,10,0xFF,0xFF,0xFF,0xFF};
    unsigned int k;
    sk9822_init();
    sk9822_color(10,20,30,16);
    assert(n==sizeof(esperado));
    for(k=0;k<n;k++)assert(enviados[k]==esperado[k]);
    printf("OK: SK9822 llama a spi_write_read: start, brillo, BGR y fin\n");
    return 0;
}
