/* Adaptacion basada en i2c-v2.c facilitado por el equipo (Norberto, 2022).
 * Misma API: i2c_start/stop/rstart/write/read y uso de SSPIF, SEN, PEN,
 * RSEN, SSPBUF, ACKDT y ACKEN. Modificaciones: timeout, bus collision,
 * comprobacion de bus libre y recuperacion; Fosc = 7.3728 MHz.
 * Este controlador NO debe habilitarse hasta verificar 3.3 V en sensores,
 * pull-ups y adaptacion de niveles a PIC a 5 V. */
#include <xc.h>
#include <stdint.h>
#include "sma_config.h"
#include "i2c-v2.h"
static unsigned char i2c_error;
static unsigned char esperar_sspif(void) {
    uint16_t n=SMA_I2C_TIMEOUT;
    while(!PIR1bits.SSPIF) {
        if(PIR2bits.BCLIF || --n==0u) {i2c_error=1u;return 0u;}
    }
    PIR1bits.SSPIF=0;
    return 1u;
}
static unsigned char esperar_libre(void) {
    uint16_t n=SMA_I2C_TIMEOUT;
    if(i2c_error) return 0u;
    while((SSPCON2 & 0x1Fu)!=0u || (SSPSTAT & 0x04u)!=0u) {
        if(PIR2bits.BCLIF || --n==0u) {i2c_error=1u;return 0u;}
    }
    return 1u;
}
void i2c_init(void) {
    TRISCbits.TRISC3=1; TRISCbits.TRISC4=1;
    SSPCONbits.SSPEN=0;
    SSPSTAT=0x80u; /* SMP=1, CKE=0: 100 kHz aproximados */
    SSPCON=0x28u; /* SSPEN=1, MSSP I2C master */
    SSPCON2=0u;
    SSPADD=18u; /* 7.3728MHz/[4(18+1)] = 97.01 kHz */
    PIR1bits.SSPIF=0; PIR2bits.BCLIF=0;
    i2c_error=0u;
}
unsigned char i2c_bus_ok(void) {return (unsigned char)(!i2c_error && !PIR2bits.BCLIF);}
void i2c_recover(void) {
    SSPCONbits.SSPEN=0;
    SSPCON2=0;
    PIR1bits.SSPIF=0; PIR2bits.BCLIF=0;
    SSPCONbits.SSPEN=1;
    i2c_error=0u;
}
void i2c_start(void) {
    if(!esperar_libre())return;
    PIR1bits.SSPIF=0;
    SSPCON2bits.SEN=1;
    (void)esperar_sspif();
}
void i2c_stop(void) {
    if(!esperar_libre())return;
    PIR1bits.SSPIF=0;
    SSPCON2bits.PEN=1;
    (void)esperar_sspif();
}
void i2c_rstart(void) {
    if(!esperar_libre())return;
    PIR1bits.SSPIF=0;
    SSPCON2bits.RSEN=1;
    (void)esperar_sspif();
}
unsigned char i2c_write(unsigned char I2C_data) {
    if(!esperar_libre()) return 0u;
    PIR1bits.SSPIF=0;
    SSPBUF=I2C_data;
    if(!esperar_sspif())return 0u;
    return (unsigned char)!SSPCON2bits.ACKSTAT;
}
unsigned char i2c_read(char master_ack) {
    unsigned char value;
    if(!esperar_libre())return 0u;
    PIR1bits.SSPIF=0;
    SSPCON2bits.RCEN=1;
    if(!esperar_sspif())return 0u;
    value=SSPBUF;
    if(!esperar_libre())return 0u;
    SSPCON2bits.ACKDT=master_ack?0u:1u;
    PIR1bits.SSPIF=0;
    SSPCON2bits.ACKEN=1;
    (void)esperar_sspif();
    return value;
}
