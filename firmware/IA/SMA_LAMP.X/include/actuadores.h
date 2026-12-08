#ifndef ACTUADORES_H
#define ACTUADORES_H
#include <stdint.h>
#include <stdbool.h>
typedef struct {
    uint8_t r,g,b,brillo,ventilador;
} configuracion_t;
void actuadores_init(void);
void actuadores_aplicar_inicio(const configuracion_t *cfg);
bool actuadores_solicitar_ventilador(uint8_t porcentaje);
bool actuadores_solicitar_leds(uint8_t r,uint8_t g,uint8_t b,uint8_t brillo);
void actuadores_procesar_pendientes(void);
void actuadores_leer_configuracion(configuracion_t *cfg);
bool actuadores_config_modificada(void);
void actuadores_confirmar_guardado(const configuracion_t *guardada);
#endif
