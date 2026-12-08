/* 
 * File:   pwm.h
 * Author: Daniel Alonso Hernandez Gallardo
 *
 * Created on December 8, 2026, 8:24 PM
 */

#ifndef PWM_H
#define	PWM_H

#include <xc.h>

void PWM_Init(void);
void PWM_SetDuty(unsigned char porcentaje);
#endif	/* PWM_H */

