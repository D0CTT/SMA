#ifndef SENSORES_H
#define SENSORES_H

#include <stdint.h>

/* Categorías de ruido (MO-10, PC-30) */
#define RUIDO_BAJO  0
#define RUIDO_MEDIO 1
#define RUIDO_ALTO  2

/* Bits de mediciones_t.validos */
#define MED_LUZ  0x01
#define MED_ECO2 0x02
#define MED_HUM  0x04
#define MED_TEMP 0x08

/* Estado del iAQ-Core (ENC-20): valores del fabricante + bus sin respuesta */
#define IAQ_OK         0x00
#define IAQ_OCUPADO    0x01
#define IAQ_CALENTANDO 0x10
#define IAQ_ERROR      0x80
#define IAQ_SIN_BUS    0xFF

typedef struct {
    uint16_t luz_lx;        /* lx  (cmd 0x01) */
    uint16_t eco2_ppm;      /* ppm (cmd 0x02) */
    uint16_t humedad_pct;   /* %   (cmd 0x03) */
    uint8_t  temperatura_c; /* ºC  (cmd 0x06) */
    uint8_t  estado_co2;    /* IAQ_* */
    uint8_t  validos;       /* MED_*: solo los campos marcados son medidas reales */
} mediciones_t;

void sensores_init(void);

/* Cada 10 ms: lee el ruido y actualiza el máximo de la ventana. */
void sensores_procesar_ruido(void);

/* Cada 1 s: entrega la categoría máxima y abre ventana nueva.
 * Devuelve 0 si en la ventana no hubo ninguna lectura correcta. */
uint8_t sensores_ruido_maximo_segundo(uint8_t *categoria);

/* Cada 5 s: temperatura, humedad, luz y eCO2. */
void sensores_muestrear_cinco_segundos(mediciones_t *m);

#endif /* SENSORES_H */
