#define _XTAL_FREQ 7372800UL
#include <xc.h>
#include "adc.h"


//RX
#define UART_RX_SIZE 64
static volatile unsigned char rx_buffer[UART_RX_SIZE]; // Guardar los bytes
static volatile unsigned char rx_head = 0; // Donde guardar el byte
static volatile unsigned char rx_tail = 0; // Posicion del siguiente byte que leera el programa principal

//TX

#define UART_TX_SIZE 32
static volatile unsigned char tx_buffer[UART_TX_SIZE];
static volatile unsigned char tx_head = 0;
static volatile unsigned char tx_tail = 0;

void UART_Init(void)
{
    
    //1. Configurar pines
    TRISCbits.TRISC6 = 0; //TX: salida
    TRISCbits.TRISC7 = 1; // RX: entrada
    
    //2. Configurar velocidad
    TXSTAbits.SYNC = 0; // Modo asincrono
    TXSTAbits.BRGH = 1; // Alta velocidad
    BAUDCTLbits.BRG16 = 0; // Generadir de 8 bits
    SPBRG = 47; // 9600 baudios
    
    //3. Activar UART
    RCSTAbits.SPEN = 1; //Habilitar Puerto serial
    TXSTAbits.TXEN = 1; // Habilitar transmision
    RCSTAbits.CREN = 1; // Habilitar recepcion

    // Habilitar interrupcion de recepcion UART
    PIE1bits.RCIE = 1;
    
    
}
    
void UART_SendByte(unsigned char dato)
{
    while (PIR1bits.TXIF == 0)
    {
        // Esperar a que TXREG este libre
    }
    TXREG = dato;
}

void UART_AtenderRX(void){
    unsigned char dato;
    unsigned char siguiente;

    //Recuperar la recepcion si hay desbordamiento
    if (RCSTAbits.OERR){
        RCSTAbits.CREN =0;
        RCSTAbits.CREN = 1;

    }

    // Leer todos los bytes pendientes

    while (PIR1bits.RCIF)
    {
        //Descartar bytes con errores de trama
        if(RCSTAbits.FERR){
            dato = RCREG;
            continue;
        }
        dato = RCREG;
        siguiente = (rx_head + 1)% UART_RX_SIZE;
        // Guardar solamente si hay espacio
        if (siguiente != rx_tail){
            rx_buffer[rx_head]= dato;
            rx_head = siguiente;
        }
    }  
}

unsigned char UART_ReadByte(unsigned char *dato)
{
    if(rx_head == rx_tail){
        return 0;
    }
    // Leer el siguiente byte
    *dato = rx_buffer[rx_tail];
    
    // Avanzar tail
    rx_tail = (rx_tail +1)%UART_RX_SIZE;
    
    return 1;
}

unsigned char UART_EncolarByte(unsigned char dato){
    unsigned char siguiente;
    siguiente = (tx_head + 1)% UART_TX_SIZE;
    
    //Comprobar so el bugger esta lleno
    if(siguiente == tx_tail){
        return 0;
    }
    
    // Guardar el byte
    
    tx_buffer[tx_head]=dato;
    tx_head = siguiente;
    
    //Activar interrupcion de transmision
    PIE1bits.TXIE = 1;
    return 1;
}

void UART_AtenderTX(void){
    // Comprobar si quedan dats
    if(tx_head == tx_tail){
        PIE1bits.TXIE =0;
        return;
    }
    //Enviar el siguiente byte
    TXREG = tx_buffer[tx_tail];
    tx_tail = (tx_tail+1)%UART_TX_SIZE;
    
    // desactivar TX si no hay nada q transmitir
    if(tx_head == tx_tail){
        PIE1bits.TXIE=0;
    }
}
unsigned char UART_EnviarTrama(unsigned char comando, const unsigned char *datos, unsigned char longitud){
unsigned char espacio;
unsigned char i;

// Comprobar la longitud
if(longitud <1 || longitud >4 || datos == 0){
    return 0;
}

// Calcylar espacio libre del buffer TX
if (tx_head >= tx_tail){
    espacio = UART_TX_SIZE - (tx_head - tx_tail)-1;
}
else{
    espacio = tx_tail - tx_head -1;
}
// La trama necesita longitud + 5 bytes
if (espacio < longitud+5){
    return 0;
}
// Construir la trama
UART_EncolarByte(0xAA); //Cabecera 
UART_EncolarByte(longitud); //Cuantos datos
UART_EncolarByte(comando); // Que se va a hacer

for (i=0; i<longitud; i++){
    UART_EncolarByte(datos[i]);
}
//CRC
UART_EncolarByte(0x00);
UART_EncolarByte(0x00);

return 1;
}