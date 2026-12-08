#ifndef EEPROM_CONFIG_H
#define EEPROM_CONFIG_H
#include <stdbool.h>
#include "actuadores.h"
void configuracion_defecto(configuracion_t *c);
bool configuracion_cargar(configuracion_t *c);
bool configuracion_guardar(const configuracion_t *c);
#endif
