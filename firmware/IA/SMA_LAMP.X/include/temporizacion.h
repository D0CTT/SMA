#ifndef TEMPORIZACION_H
#define TEMPORIZACION_H
#include <stdint.h>
#include <stdbool.h>
void temporizacion_init(void);
void temporizacion_isr_tick(void);
bool temporizacion_tomar_ruido(void);
bool temporizacion_tomar_segundo(void);
bool temporizacion_tomar_5s(void);
uint16_t temporizacion_ticks5ms(void);
#endif
