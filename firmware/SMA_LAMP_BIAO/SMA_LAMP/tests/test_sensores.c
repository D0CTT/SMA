/*
 * Prueba en PC de la lógica de sensores.c (sin hardware).
 * gcc -Wall -Wextra -I../include -DSMA_BUS_3V3_VALIDADO=1 \
 *     -DSMA_CONVERSION_ANALOGICA_VALIDADA=1 test_sensores.c ../src/sensores.c && ./a.out
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "sma_config.h"
#include "sensores.h"

/* ---- stubs de adc / i2c ---- */
static uint16_t adc_val[3];
static uint8_t adc_ok = 1;
static uint8_t i2c_ok = 1;
static uint16_t veml_cuentas;
static uint8_t iaq[3];

void adc_init(void) {}
uint8_t adc_leer(uint8_t c, uint16_t *v) { if (!adc_ok) return 0; *v = adc_val[c]; return 1; }
void i2c_init(void) {}
uint8_t i2c_escribir_reg16(uint8_t d, uint8_t r, uint16_t v) { (void)d; (void)r; (void)v; return i2c_ok; }
uint8_t i2c_leer_reg16(uint8_t d, uint8_t r, uint16_t *v) { (void)d; (void)r; if (i2c_ok) *v = veml_cuentas; return i2c_ok; }
uint8_t i2c_leer_bytes(uint8_t d, uint8_t *b, uint8_t n) { (void)d; if (i2c_ok) memcpy(b, iaq, n); return i2c_ok; }

static uint8_t ruido_de(uint16_t adc)
{
    uint8_t cat = 0xEE;
    adc_val[SMA_ADC_CANAL_RUIDO] = adc;
    sensores_procesar_ruido();
    assert(sensores_ruido_maximo_segundo(&cat));
    return cat;
}

int main(void)
{
    mediciones_t m;
    uint8_t cat;

    sensores_init();

    /* MO-10: límites */
    assert(ruido_de(0) == RUIDO_BAJO);
    assert(ruido_de(400) == RUIDO_BAJO);
    assert(ruido_de(401) == RUIDO_MEDIO);
    assert(ruido_de(900) == RUIDO_MEDIO);
    assert(ruido_de(901) == RUIDO_ALTO);
    assert(ruido_de(1023) == RUIDO_ALTO);

    /* MO-20: máximo de la ventana y reinicio */
    adc_val[SMA_ADC_CANAL_RUIDO] = 100; sensores_procesar_ruido();
    adc_val[SMA_ADC_CANAL_RUIDO] = 950; sensores_procesar_ruido();
    adc_val[SMA_ADC_CANAL_RUIDO] = 500; sensores_procesar_ruido();
    assert(sensores_ruido_maximo_segundo(&cat) && cat == RUIDO_ALTO);
    assert(!sensores_ruido_maximo_segundo(&cat));      /* ventana vacía */
    adc_ok = 0; sensores_procesar_ruido(); adc_ok = 1; /* fallo ADC no inventa dato */
    assert(!sensores_ruido_maximo_segundo(&cat));

    /* 5 s: todo correcto. 51 cuentas ~ 249 mV ~ 25 ºC; 0,5*1023 -> ~55 %RH a 25 ºC */
    adc_val[SMA_ADC_CANAL_TEMPERATURA] = 51;
    adc_val[SMA_ADC_CANAL_HUMEDAD] = 512;
    veml_cuentas = 1000;                    /* 460,8 lx */
    iaq[0] = 0x02; iaq[1] = 0x58; iaq[2] = IAQ_OK;  /* 600 ppm */
    sensores_muestrear_cinco_segundos(&m);
    assert(m.validos == (MED_TEMP | MED_HUM | MED_LUZ | MED_ECO2));
    assert(m.temperatura_c == 25);
    assert(m.humedad_pct == 55);
    assert(m.luz_lx == 461);
    assert(m.eco2_ppm == 600 && m.estado_co2 == IAQ_OK);

    /* HIH-4000 en los extremos: 0 V -> imposible; 0,16*Vs -> 0 %; Vs -> imposible */
    adc_val[SMA_ADC_CANAL_HUMEDAD] = 0;    sensores_muestrear_cinco_segundos(&m);
    assert(!(m.validos & MED_HUM));
    adc_val[SMA_ADC_CANAL_HUMEDAD] = 164;  sensores_muestrear_cinco_segundos(&m);
    assert((m.validos & MED_HUM) && m.humedad_pct == 0);
    adc_val[SMA_ADC_CANAL_HUMEDAD] = 1023; sensores_muestrear_cinco_segundos(&m);
    assert(!(m.validos & MED_HUM));
    adc_val[SMA_ADC_CANAL_HUMEDAD] = 512;

    /* LM35 fuera de rango (> 150 ºC) */
    adc_val[SMA_ADC_CANAL_TEMPERATURA] = 400;  sensores_muestrear_cinco_segundos(&m);
    assert(!(m.validos & MED_TEMP) && (m.validos & MED_HUM)); /* humedad compensa a 25 ºC */
    adc_val[SMA_ADC_CANAL_TEMPERATURA] = 51;

    /* iAQ-Core calentando: no hay medida, pero se informa el estado (ENC-20) */
    iaq[2] = IAQ_CALENTANDO;
    sensores_muestrear_cinco_segundos(&m);
    assert(!(m.validos & MED_ECO2) && m.estado_co2 == IAQ_CALENTANDO);
    assert(m.validos & MED_LUZ);
    iaq[2] = IAQ_OK;

    /* VEML saturado */
    veml_cuentas = 0xFFFF;
    sensores_muestrear_cinco_segundos(&m);
    assert(!(m.validos & MED_LUZ));
    veml_cuentas = 1000;

    /* Fallo de bus: solo caen luz y eCO2; VEML se reconfigura y vuelve al ciclo siguiente */
    i2c_ok = 0;
    sensores_muestrear_cinco_segundos(&m);
    assert(m.validos == (MED_TEMP | MED_HUM) && m.estado_co2 == IAQ_SIN_BUS);
    i2c_ok = 1;
    sensores_muestrear_cinco_segundos(&m);   /* reconfigura VEML */
    assert(!(m.validos & MED_LUZ) && (m.validos & MED_ECO2));
    sensores_muestrear_cinco_segundos(&m);
    assert(m.validos & MED_LUZ);

    puts("test_sensores: OK");
    return 0;
}
