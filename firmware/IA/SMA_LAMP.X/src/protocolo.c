#include "sma_config.h"
#include "protocolo.h"
#include "uart.h"
#include "actuadores.h"
/* STM_RecepcionUART implementada por byte, sin parsear tramas en la ISR. */
typedef enum { CABECERA,LONGITUD,COMANDO,DATOS,CRC_1,CRC_2 } estado_t;
static estado_t estado;
static uint8_t largo,comando,n,datos[SMA_TRAMA_MAX_DATOS];
static uint16_t ultimo_tick,invalidas;
static uint8_t longitud_decodificar(uint8_t valor) {
#if SMA_LENGTH_MODE == 0
    return valor;
#elif SMA_LENGTH_MODE == 1
    return (valor>0u)? (uint8_t)(valor-1u):255u;
#else
#error "SMA_LENGTH_MODE debe ser 0 o 1"
#endif
}
static uint8_t longitud_codificar(uint8_t datos_n) {
#if SMA_LENGTH_MODE == 0
    return datos_n;
#elif SMA_LENGTH_MODE == 1
    return (uint8_t)(datos_n+1u);
#else
#error "SMA_LENGTH_MODE debe ser 0 o 1"
#endif
}
static uint8_t esperados(uint8_t cmd) {
    if(cmd==0x04u) return 1u;
    if(cmd==0x05u) return 4u;
    return 255u;
}
void protocolo_reset(void) {estado=CABECERA;largo=0;n=0;comando=0;}
void protocolo_init(void) {invalidas=0;ultimo_tick=0;protocolo_reset();}
uint16_t protocolo_tramas_invalidas(void) {return invalidas;}
void protocolo_check_timeout(uint16_t tick) {
    if(estado!=CABECERA && (uint16_t)(tick-ultimo_tick)>SMA_TIMEOUT_TRAMA_TICKS) {
        ++invalidas;protocolo_reset();
    }
}
static void rechazar(void) {++invalidas;protocolo_reset();}
void protocolo_feed(uint8_t b,uint16_t tick) {
    protocolo_check_timeout(tick);
    ultimo_tick=tick;
    switch(estado) {
        case CABECERA:
            if(b==0xAAu) estado=LONGITUD;
            break;
        case LONGITUD:
            largo=longitud_decodificar(b);
            if(largo==255u || largo>SMA_TRAMA_MAX_DATOS) rechazar();
            else estado=COMANDO;
            break;
        case COMANDO:
            comando=b;
            if(largo!=esperados(comando)) rechazar();
            else {n=0;estado=DATOS;}
            break;
        case DATOS:
            datos[n++]=b;
            if(n==largo) estado=CRC_1;
            break;
        case CRC_1:
            if(b!=0u) rechazar();
            else estado=CRC_2;
            break;
        case CRC_2:
            if(b!=0u) {rechazar();break;}
            if(comando==0x04u) {
                if(!actuadores_solicitar_ventilador(datos[0])) ++invalidas;
            } else if(comando==0x05u) {
                if(!actuadores_solicitar_leds(datos[0],datos[1],datos[2],datos[3])) ++invalidas;
            }
            protocolo_reset();
            break;
        default: protocolo_reset(); break;
    }
}
/* CRC=0x0000: asi lo fija PC-10 para ESTA VERSION, no es un CRC calculado. */
bool protocolo_enviar(uint8_t cmd,const uint8_t *data,uint8_t data_n) {
    uint8_t trama[9],i; /* cabecera + len + cmd + MAX 4 + CRC2 = 9 */
    if(data_n>SMA_TRAMA_MAX_DATOS) return false;
    trama[0]=0xAAu;trama[1]=longitud_codificar(data_n);trama[2]=cmd;
    for(i=0;i<data_n;++i)trama[3u+i]=data[i];
    trama[3u+data_n]=0u;trama[4u+data_n]=0u;
    return uart_tx_push_packet(trama,(uint8_t)(5u+data_n));
}
