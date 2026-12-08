#include <stdint.h>
#include <stdbool.h>
#include "sma_config.h"
#include "sensores.h"
#include "adc.h"
#include "i2c.h"
static uint8_t max_ruido;
#if SMA_BUS_3V3_VALIDADO && SMA_LUX_USA_VEML7700
static bool veml_inicializado;
#endif
uint8_t sensores_clasificar_ruido(uint16_t x) {
    if(x<=400u)return 0u;
    if(x<=900u)return 1u;
    return 2u;
}
void sensores_init(void) {
    max_ruido=0;
    adc_init();
    /* Requiere hardware 3.3V validado ANTES de energizar el circuito. */
#if SMA_BUS_3V3_VALIDADO
    i2c_init();
#if SMA_LUX_USA_VEML7700
    veml_inicializado=i2c_write_reg16_le(0x10u,0x00u,SMA_VEML_GAIN_IT);
#endif
#endif
}
void sensores_muestrear_ruido(void) {
    uint16_t raw;
    uint8_t categ;
    if(!adc_leer(SMA_AN_RUIDO,&raw))return;
    categ=sensores_clasificar_ruido(raw);
    if(categ>max_ruido)max_ruido=categ;
}
uint8_t sensores_cerrar_segundo_ruido(void) {
    uint8_t r=max_ruido;
    max_ruido=0;
    return r;
}
void sensores_muestrear_cinco_segundos(mediciones_t *m) {
    m->validos=0;m->lux=0;m->co2_ppm=0;
    m->humedad_pct=0;m->temperatura_c=0;
#if SMA_CONVERSION_ANALOGICA_VALIDADA
    /* LM35: 10mV/grado C. Referencia ADC nominal VDD = 5000mV.
       Verificar rango fisico, canal, masa y Vref con instrumento. */
    {
        uint16_t raw;
        uint32_t temp_c;
        if(adc_leer(SMA_AN_TEMPERATURA,&raw)) {
            temp_c=((uint32_t)raw*SMA_ADC_VREF_MV+5115u)/10230u;
            if(temp_c<=150u) {
                m->temperatura_c=(uint8_t)temp_c;
                m->validos|=SENSOR_TEMP_VALIDO;
            }
        }
    }
    /* HIH-4000: Vsensor = Vref ADC (ratiometrico).
       Sensor RH = ((Vout/Vs)-0.16)/0.0062;
       True RH = Sensor RH/(1.0546-0.00216*T).
       Aproximacion entera con resultado al % mas cercano. */
    if(m->validos&SENSOR_TEMP_VALIDO) {
        uint16_t raw;
        if(adc_leer(SMA_AN_HUMEDAD,&raw)) {
            int32_t ratio=(int32_t)(((uint32_t)raw*1000000UL)/1023u);
            int32_t sensorRH10=((ratio-160000L)*10L)/6200L;
            int32_t den=10546L-((216L*m->temperatura_c)/10L);
            if(den>0L && sensorRH10>=0L) {
                int32_t verdaderoRH10=(sensorRH10*10000L+den/2L)/den;
                if(verdaderoRH10>=0L && verdaderoRH10<=1000L) {
                    m->humedad_pct=(uint16_t)((verdaderoRH10+5L)/10L);
                    m->validos|=SENSOR_HUM_VALIDO;
                }
            }
        }
    }
#endif
#if SMA_BUS_3V3_VALIDADO
#if SMA_LUX_USA_VEML7700
    if(veml_inicializado) {
        uint16_t raw;
        if(i2c_read_reg16_le(0x10u,0x04u,&raw) && raw!=65535u) {
            /* GAIN=1/8, IT=100ms, resolucion 0.4608 lux/cuenta. */
            m->lux=(uint16_t)(((uint32_t)raw*4608UL+5000UL)/10000UL);
            m->validos|=SENSOR_LUX_VALIDO;
        }
    }
#endif
#if SMA_CO2_USA_IAQ_CORE
    {
        uint8_t b[3];
        /* iAQ-Core: SOLO lectura de direccion 0x5A, NO escribir.
           0..1 = eCO2 MSB primero; 2 = estado (0x00 valido). */
        if(i2c_read_bytes(0x5Au,b,3u) && b[2]==0u) {
            m->co2_ppm=((uint16_t)b[0]<<8)|b[1];
            m->validos|=SENSOR_CO2_VALIDO;
        }
    }
#endif
#endif
}
