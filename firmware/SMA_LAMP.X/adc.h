/* 
 * File:   adc.h
 * Author: Daniel Alonso Hernandez Gallardo
 *
 * Created on December 8, 2026, 6:21 PM
 */

#ifndef ADC_H
#define	ADC_H
#define ADC_ERROR 0xFFFFU
void ADC_Init();
unsigned int ADC_Leer(unsigned char canal);
#endif	/* ADC_H */

