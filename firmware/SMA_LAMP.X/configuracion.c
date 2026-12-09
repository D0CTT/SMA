#include <xc.h>
#include "configuracion.h"

#define EEPROM_FIRMA       0x00
#define EEPROM_VERSION     0x01
#define EEPROM_ROJO        0x02
#define EEPROM_VERDE       0x03
#define EEPROM_AZUL        0x04
#define EEPROM_BRILLO      0x05
#define EEPROM_VENTILADOR  0x06
#define EEPROM_XOR         0x07


unsigned char Configuracion_CalcularXOR(const Configuracion *config)
{
    return 0x53 ^ 0x01 ^
           config->rojo ^
           config->verde ^
           config->azul ^
           config->brillo ^
           config->ventilador;
}


void Configuracion_Cargar(Configuracion *config)
{
    Configuracion leida;

    // Valores predeterminados
    config->ventilador = 0;
    config->rojo = 255;
    config->verde = 255;
    config->azul = 255;
    config->brillo = 16;

    // Comprobar firma y version
    if (eeprom_read(EEPROM_FIRMA) != 0x53 ||
        eeprom_read(EEPROM_VERSION) != 0x01)
    {
        return;
    }

    // Recuperar datos
    leida.rojo = eeprom_read(EEPROM_ROJO);
    leida.verde = eeprom_read(EEPROM_VERDE);
    leida.azul = eeprom_read(EEPROM_AZUL);
    leida.brillo = eeprom_read(EEPROM_BRILLO);
    leida.ventilador = eeprom_read(EEPROM_VENTILADOR);

    // Validar rangos
    if (leida.brillo > 31 || leida.ventilador > 100)
    {
        return;
    }

    // Comprobar integridad
    if (eeprom_read(EEPROM_XOR) !=
        Configuracion_CalcularXOR(&leida))
    {
        return;
    }

    // Aplicar configuracion recuperada
    *config = leida;
}




void Configuracion_Guardar(const Configuracion *config)
{
    if (config->ventilador > 100 || config->brillo > 31)
    {
        return;
    }

    // Invalidar el registro mientras se actualiza
    eeprom_write(EEPROM_FIRMA, 0x00);

    // Guardar version y parametros
    eeprom_write(EEPROM_VERSION, 0x01);
    eeprom_write(EEPROM_ROJO, config->rojo);
    eeprom_write(EEPROM_VERDE, config->verde);
    eeprom_write(EEPROM_AZUL, config->azul);
    eeprom_write(EEPROM_BRILLO, config->brillo);
    eeprom_write(EEPROM_VENTILADOR, config->ventilador);

    // Guardar comprobacion de integridad
    eeprom_write(EEPROM_XOR,
                 Configuracion_CalcularXOR(config));

    // Confirmar el registro al final
    eeprom_write(EEPROM_FIRMA, 0x53);

    while (EECON1bits.WR);
}

