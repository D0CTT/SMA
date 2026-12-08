#ifndef ADC_H
#define ADC_H

#include <stdint.h>

/* AN0..AN2 analógicos, resto digitales (ANSELH=0 deja RB en digital). */
void adc_init(void);

/* Devuelve 1 y deja en *valor el resultado 0..1023; 0 si canal inválido o timeout. */
uint8_t adc_leer(uint8_t canal, uint16_t *valor);

#endif /* ADC_H */
