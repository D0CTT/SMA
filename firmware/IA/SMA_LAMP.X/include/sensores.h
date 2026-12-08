#ifndef SENSORES_H
#define SENSORES_H
#include <stdint.h>
#include <stdbool.h>
#define SENSOR_LUX_VALIDO  0x01u
#define SENSOR_CO2_VALIDO  0x02u
#define SENSOR_HUM_VALIDO  0x04u
#define SENSOR_TEMP_VALIDO 0x08u
typedef struct {
    uint16_t lux, co2_ppm, humedad_pct;
    uint8_t temperatura_c;
    uint8_t validos;
} mediciones_t;
void sensores_init(void);
void sensores_muestrear_ruido(void);
uint8_t sensores_cerrar_segundo_ruido(void);
void sensores_muestrear_cinco_segundos(mediciones_t *m);
uint8_t sensores_clasificar_ruido(uint16_t adc);
#endif
