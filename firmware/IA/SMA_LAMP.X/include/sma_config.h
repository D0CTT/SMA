#ifndef SMA_CONFIG_H
#define SMA_CONFIG_H
/* CONFIGURACION COMUN. Revisar con esquema KiCad y SMA_COMP antes de grabar. */
#define _XTAL_FREQ 7372800UL

/* Longitud: 0 = numero de bytes de DATOS (HIPOTESIS PROVISIONAL).
   1 = numero de bytes COMANDO + DATOS. Debe coincidir con SMA_COMP. */
#define SMA_LENGTH_MODE 0

/* Mapa provisional deducido del esquema compartido: verificar fisicamente. */
#define SMA_AN_RUIDO        0u /* RA0 / AN0 */
#define SMA_AN_TEMPERATURA  1u /* RA1 / AN1 */
#define SMA_AN_HUMEDAD      2u /* RA2 / AN2 */
#define SMA_LED_COUNT       1u /* Numero REAL de chips SK9822 en cadena */
/* SPI de practicas adaptada: LED DATA=RB0, CLK=RB1; ventilador=RC2/CCP1; UART=RC6/RC7;
   I2C SCL=RC3, SDA=RC4. Verificar que los conectores lo respetan. */

/* Datasheets recibidos: VEML7700 (0x10) e iAQ-Core (0x5A).
   NO ACTIVAR el bus externo hasta verificar 3.3 V, pull-ups y niveles. */
#define SMA_BUS_3V3_VALIDADO 0u  /* Cambiar a 1 solo tras revision hardware */
#define SMA_LUX_USA_VEML7700 1u
#define SMA_CO2_USA_IAQ_CORE 1u
#define SMA_VEML_GAIN_IT 0x1000u /* gain 1/8, integracion 100 ms */
#define SMA_ADC_VREF_MV 5000UL /* medir VDD/VREF; LM35: 10 mV/ grados C */

/* LM35 e HIH-4000 identificados por sus hojas de datos. Activar SOLO
   tras comprobar canales, referencias, alimentaciones y calibracion. */
#define SMA_CONVERSION_ANALOGICA_VALIDADA 0u
/* HIH-4000 usa el mismo VDD que la referencia ADC para formula ratiometrica.
   Si no es asi, hay que reformular usando Vsensor y Vref reales. */

/* Interpretacion provisional de los 2 bytes de humedad: porcentaje entero,
   entero sin signo big-endian. Confirmar codificacion de SMA_COMP. */
#define SMA_UART_RX_SIZE 64u
#define SMA_UART_TX_SIZE 96u
#define SMA_TRAMA_MAX_DATOS 4u
#define SMA_TIMEOUT_TRAMA_TICKS 10u  /* 50 ms nominales (ticks de 5 ms) */
#define SMA_I2C_TIMEOUT 60000u /* limite de bucle: ajustar segun clock stretching */

#endif
