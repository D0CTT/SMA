#ifndef PROTOCOLO_H
#define PROTOCOLO_H
#include <stdint.h>
#include <stdbool.h>
void protocolo_init(void);
void protocolo_reset(void);
void protocolo_feed(uint8_t byte, uint16_t tick_actual);
void protocolo_check_timeout(uint16_t tick_actual);
bool protocolo_enviar(uint8_t comando,const uint8_t *datos,uint8_t n);
uint16_t protocolo_tramas_invalidas(void);
#endif
