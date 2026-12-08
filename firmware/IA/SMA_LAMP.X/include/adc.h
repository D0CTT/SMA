#ifndef ADC_H
#define ADC_H
#include <stdint.h>
#include <stdbool.h>
void adc_init(void);
bool adc_leer(uint8_t canal,uint16_t *out);
#endif
