/* 
 * File:   timer0.h
 * Author: Daniel Alonso Hernandez Gallardo
 *
 * Created on December 8, 2026, 5:51 PM
 */


#ifndef TIMER0_H
#define TIMER0_H

#include <xc.h>

void Timer0_Init(void);
void Timer0_Atender(void);

extern volatile unsigned char aviso_10ms;
extern volatile unsigned char aviso_1s;
extern volatile unsigned char aviso_5s;
#endif	/* TIMER0_H */

