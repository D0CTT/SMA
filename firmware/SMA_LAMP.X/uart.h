/* 
 * File:   uart.h
 * Author: Daniel Alonso Hernandez Gallardo
 *
 * Created on December 7, 2026, 2:59 PM
 */


#ifndef UART_H
#define UART_H

#include <xc.h>

void UART_Init(void);
void UART_SendByte(unsigned char dato);
void UART_AtenderRX(void);
unsigned char UART_ReadByte(unsigned char *dato);
unsigned char UART_EncolarByte(unsigned char dato);
void UART_AtenderTX(void);
unsigned char UART_EnviarTrama(unsigned char comando, const unsigned char *datos, unsigned char longitud);

#endif


