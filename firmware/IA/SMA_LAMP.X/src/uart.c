#include <xc.h>
#include "sma_config.h"
#include "uart.h"
static volatile uint8_t rx[SMA_UART_RX_SIZE],tx[SMA_UART_TX_SIZE];
static volatile uint8_t rh,rt,th,tt;
static volatile uint8_t rx_error;
static volatile uint16_t errors;
static uint8_t next_rx(uint8_t i){ ++i; if(i>=SMA_UART_RX_SIZE)i=0; return i; }
static uint8_t next_tx(uint8_t i){ ++i; if(i>=SMA_UART_TX_SIZE)i=0; return i; }

void uart_init(void) {
    rh=rt=th=tt=0; rx_error=0; errors=0;
    TRISCbits.TRISC6=0; TRISCbits.TRISC7=1;
    TXSTAbits.SYNC=0; TXSTAbits.BRGH=1;
    BAUDCTLbits.BRG16=0; SPBRGH=0; SPBRG=47; /* 9600 exacto */
    TXSTAbits.TX9=0; RCSTAbits.RX9=0;
    RCSTAbits.SPEN=1; TXSTAbits.TXEN=1; RCSTAbits.CREN=1;
    PIE1bits.TXIE=0; PIE1bits.RCIE=1;
}
/* Politica de recuperacion: al detectar trama contaminada se limpia la cola
   RX que existia EN ESE INSTANTE. Nuevos bytes se reciben posteriormente.
   Puede perderse parte de una trama valida, pero nunca se mezclan tramas. */
static void isr_error(void) {
    rt=rh;
    rx_error=1;
    ++errors;
}
void uart_isr_rx(void) {
    uint8_t b,n;
    if(RCSTAbits.OERR) {
        RCSTAbits.CREN=0; RCSTAbits.CREN=1;
        isr_error(); return;
    }
    if(RCSTAbits.FERR) {
        (void)RCREG; /* leer elimina byte defectuoso */
        isr_error(); return;
    }
    b=RCREG;
        n=next_rx(rh);
    if(n==rt) {isr_error(); return;}
    rx[rh]=b;
    rh=n;
}
void uart_isr_tx(void) {
    if(tt==th) {PIE1bits.TXIE=0; return;}
    TXREG=tx[tt];
    tt=next_tx(tt);
}
uint8_t uart_rx_event(uint8_t *b) {
    uint8_t code=0u;
    uint8_t gie=INTCONbits.GIE;
    INTCONbits.GIE=0;
    if(rx_error) {rx_error=0;code=2u;}
    else if(rt!=rh) { *b=rx[rt];rt=next_rx(rt);code=1u; }
    INTCONbits.GIE=gie;
    return code;
}
uint16_t uart_rx_errors(void) {
    uint16_t v; uint8_t gie=INTCONbits.GIE;
    INTCONbits.GIE=0;v=errors;INTCONbits.GIE=gie;
    return v;
}
/* Se encola la trama COMPLETA o nada. Interrupcion TX enmascarada mientras
   el productor modifica el anillo. No se necesita espera activa UART. */
bool uart_tx_push_packet(const uint8_t *bytes,uint8_t n) {
    uint8_t i,freepos,next,old_ie;
    if(n==0u || n>=SMA_UART_TX_SIZE) return false;
    old_ie=PIE1bits.TXIE; PIE1bits.TXIE=0;
    /* Espacio comprobado sin tocar los punteros; ISR TX no corre con TXIE=0. */
    freepos=th;
    for(i=0;i<n;++i) {
        next=next_tx(freepos);
        if(next==tt){PIE1bits.TXIE=old_ie;return false;}
        freepos=next;
    }
    for(i=0;i<n;++i) {tx[th]=bytes[i];th=next_tx(th);}
    PIE1bits.TXIE=1;
    return true;
}
