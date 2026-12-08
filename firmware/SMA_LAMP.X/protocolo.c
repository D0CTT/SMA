#include "protocolo.h"

// Estados del protocolo
#define ESPERAR_CABECERA 0
#define LEER_LONGITUD    1
#define LEER_COMANDO     2
#define LEER_DATOS       3
#define LEER_CRC1        4
#define LEER_CRC2        5
static unsigned char estado = ESPERAR_CABECERA;
static unsigned char longitud = 0;
static unsigned char comando = 0;
static unsigned char indice = 0;
static unsigned char datos[4];
unsigned char Protocolo_RecibirByte(unsigned char byte,OrdenUART *orden){
    orden; 

    switch (estado)
    {
        case ESPERAR_CABECERA:

            if (byte == 0xAA)
            {
                estado = LEER_LONGITUD;
            }

            break;

        case LEER_LONGITUD:
            
            longitud = byte;
            if(longitud >= 1 && longitud <= 4){
                estado = LEER_COMANDO;
            }
            else
            {
                estado = ESPERAR_CABECERA;
            }
            break;
            
        case LEER_COMANDO:
            comando = byte;
 
            if ((comando == CMD_VENTILADOR && longitud == 1)|| 
                    (comando == CMD_LEDS && longitud  == 4)){
                indice = 0;
                estado = LEER_DATOS;
            }else{
                estado = ESPERAR_CABECERA;
            }
            break;
        case LEER_DATOS: 
            datos[indice] = byte;
            indice++;
            if(indice == longitud){
                estado = LEER_CRC1;
            }
            break;
        case LEER_CRC1:
            if(byte == 0x00){
                estado = LEER_CRC2;
            }else{
                estado = ESPERAR_CABECERA;
            }
            break;
        case LEER_CRC2:
            estado = ESPERAR_CABECERA;
            
            if(byte == 0x00){
                if(comando == CMD_VENTILADOR  && datos[0]>100){
                    break;
                }
                if(comando == CMD_LEDS && datos[3]>31){
                    break;
                }
                orden ->comando = comando;
                for(unsigned char i = 0; i <longitud; i++){
                    orden->datos[i] = datos[i];
                }
                return 1;
            }
            break;
    }

    return 0;
}

