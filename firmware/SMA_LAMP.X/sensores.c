#include "sma_config.h"
#include "adc.h"
#include "i2c-v2.h"
#include "i2c.h"
#include "sensores.h"

#define VEML_DIR       0x10
#define VEML_REG_CONF  0x00
#define VEML_REG_ALS   0x04
#define VEML_CONF      0x1000u  /* ganancia 1/8, integración 100 ms, encendido */
#define VEML_MLUX_CTA  4608UL   /* 0,4608 lx/cuenta con esa configuración (x10000) */

#define IAQ_DIR        0x5A     /* solo lectura: escribirle puede bloquear el sensor */

#define RUIDO_NINGUNO  0xFF

static uint8_t ruido_max = RUIDO_NINGUNO;
#if SMA_BUS_3V3_VALIDADO
static uint8_t veml_listo;
#endif

static uint8_t categoria_ruido(uint16_t adc)
{
    if (adc <= 400) return RUIDO_BAJO;
    if (adc <= 900) return RUIDO_MEDIO;
    return RUIDO_ALTO;
}

void sensores_init(void)
{
    ruido_max = RUIDO_NINGUNO;
#if SMA_BUS_3V3_VALIDADO
    veml_listo = i2c_escribir_reg16(VEML_DIR, VEML_REG_CONF, VEML_CONF);
#endif
}


void sensores_procesar_ruido(void)
{
    unsigned int adc;
    unsigned char cat;

    adc = ADC_Leer(SMA_ADC_CANAL_RUIDO);

    if (adc == ADC_ERROR)
    {
        return;
    }

    cat = categoria_ruido(adc);

    if (ruido_max == RUIDO_NINGUNO || cat > ruido_max)
    {
        ruido_max = cat;
    }
}


uint8_t sensores_ruido_maximo_segundo(uint8_t *categoria)
{
    uint8_t max = ruido_max;

    ruido_max = RUIDO_NINGUNO;
    if (max == RUIDO_NINGUNO)
        return 0;
    *categoria = max;
    return 1;
}

#if SMA_CONVERSION_ANALOGICA_VALIDADA
/* LM35: 10 mV/ºC. Rango del LM35 en montaje básico: 2..150 ºC. */
static uint8_t leer_temperatura(uint8_t *t)
{
    uint16_t adc;
    uint16_t c;

    if (!adc_leer(SMA_ADC_CANAL_TEMPERATURA, &adc))
        return 0;
    c = (uint16_t)(((uint32_t)adc * SMA_ADC_VREF_MV / 1023u + 5u) / 10u);
    if (c > 150u)
        return 0;
    *t = (uint8_t)c;
    return 1;
}

/* HIH-4000 ratiométrico (alimentado y referido a VDD):
 * Vout/Vs = 0,0062 RH + 0,16 ; RHreal = RH / (1,0546 - 0,00216 T) */
static uint8_t leer_humedad(uint8_t t, uint16_t *rh)
{
    uint16_t adc;
    int32_t r, den, h;

    if (!adc_leer(SMA_ADC_CANAL_HUMEDAD, &adc))
        return 0;
    r   = (int32_t)adc * 10000L / 1023L - 1600L;   /* (Vout/Vs - 0,16) x 10^4 */
    den = 62L * (105460L - 216L * (int32_t)t);
    h   = (r * 100000L + (r >= 0 ? den / 2 : -den / 2)) / den;
    if (h < -5 || h > 105)          /* fuera de la tolerancia del sensor: imposible */
        return 0;
    *rh = (uint16_t)(h < 0 ? 0 : (h > 100 ? 100 : h));
    return 1;
}
#endif

#if SMA_BUS_3V3_VALIDADO
/* shortcut: sin la corrección no lineal de Vishay (> ~1000 lx el error crece);
 * añadirla si se cotejan lecturas altas con luxómetro. */
static uint8_t leer_luz(uint16_t *lx)
{
    uint16_t cuentas;

    if (!veml_listo) {   /* reintento de configuración; se mide en el siguiente ciclo */
        veml_listo = i2c_escribir_reg16(VEML_DIR, VEML_REG_CONF, VEML_CONF);
        return 0;
    }
    if (!i2c_leer_reg16(VEML_DIR, VEML_REG_ALS, &cuentas)) {
        veml_listo = 0;  /* pudo perder la configuración (reset o desconexión) */
        return 0;
    }
    if (cuentas == 0xFFFFu)  /* saturado: no es una medida */
        return 0;
    *lx = (uint16_t)(((uint32_t)cuentas * VEML_MLUX_CTA + 5000UL) / 10000UL);
    return 1;
}

static uint8_t leer_eco2(uint16_t *ppm, uint8_t *estado)
{
    uint8_t b[3];

    if (!i2c_leer_bytes(IAQ_DIR, b, 3)) {
        *estado = IAQ_SIN_BUS;
        return 0;
    }
    *estado = b[2];
    if (b[2] != IAQ_OK)
        return 0;
    *ppm = ((uint16_t)b[0] << 8) | b[1];
    return 1;
}
#endif

void sensores_muestrear_cinco_segundos(mediciones_t *m)
{
    m->validos = 0;
    m->estado_co2 = IAQ_SIN_BUS;

#if SMA_CONVERSION_ANALOGICA_VALIDADA
    if (leer_temperatura(&m->temperatura_c))
        m->validos |= MED_TEMP;
    /* sin temperatura válida se compensa a 25 ºC (factor ~1) */
    if (leer_humedad((m->validos & MED_TEMP) ? m->temperatura_c : 25u, &m->humedad_pct))
        m->validos |= MED_HUM;
#endif

#if SMA_BUS_3V3_VALIDADO
    if (leer_luz(&m->luz_lx))
        m->validos |= MED_LUZ;
    if (leer_eco2(&m->eco2_ppm, &m->estado_co2))
        m->validos |= MED_ECO2;
#endif
}
