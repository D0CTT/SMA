/*
 * sma_config.h - parámetros compartidos de SMA_LAMP.
 * Copia principal: Carlos. Aquí solo lo que usan ADC, I2C y sensores.
 */
#ifndef SMA_CONFIG_H
#define SMA_CONFIG_H

#define _XTAL_FREQ 7372800UL   /* cristal Y1 7,3728 MHz (no 20 MHz de prácticas) */

/* Bus probado en la placa: SDA/SCL ~4,5 V y lectura del VEML7700 (programa aparte). */
#ifndef SMA_BUS_3V3_VALIDADO
#define SMA_BUS_3V3_VALIDADO 1
#endif

/* Poner a 1 solo tras medir la ganancia del CA y contrastar LM35/HIH-4000. */
#ifndef SMA_CONVERSION_ANALOGICA_VALIDADA
#define SMA_CONVERSION_ANALOGICA_VALIDADA 0
#endif

#define SMA_ADC_VREF_MV 5000UL  /* Vref = VDD, 5 V medidos */

/* Canales ADC según PCB: conector J7 pines 1..3 -> RA0..RA2 */
#define SMA_ADC_CANAL_RUIDO       0   /* RA0/AN0, J7-1 */
#define SMA_ADC_CANAL_HUMEDAD     1   /* RA1/AN1, J7-2 */
#define SMA_ADC_CANAL_TEMPERATURA 2   /* RA2/AN2, J7-3 */

/* I2C en RC3/SCL (J4-2) y RC4/SDA (J4-1): FOSC/(4*(18+1)) = 97 kHz */
#define SMA_I2C_SSPADD 18

#endif /* SMA_CONFIG_H */
