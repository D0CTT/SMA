#ifndef UART_H
#define UART_H
#include <stdint.h>
#include <stdbool.h>
void uart_init(void);
void uart_isr_rx(void);
void uart_isr_tx(void);
/* 0 = sin evento, 1 = byte valido, 2 = error detectado y cola saneada.
   Lectura atomica, para no procesar bytes tras error con parser antiguo. */
uint8_t uart_rx_event(uint8_t *byte);
bool uart_tx_push_packet(const uint8_t *bytes, uint8_t n);
uint16_t uart_rx_errors(void);
#endif
