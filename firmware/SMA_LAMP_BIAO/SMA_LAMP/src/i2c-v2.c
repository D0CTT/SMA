// General routines for i2c comunications
// Adaptación SMA_LAMP: espera con timeout en vez de bucle infinito, detección
// de colisión (BCLIF) y, tras un error, las funciones no tocan el MSSP hasta
// i2c_recover(). Ver i2c-v2.h.

#include <xc.h>
#include "sma_config.h"
#include "i2c-v2.h"

// shortcut: timeout en iteraciones de CPU (~4 us c/u -> ~20 ms), calibrar con osciloscopio.
#define I2C_TIMEOUT 5000U

static unsigned char i2c_error;

void wait_MSSP(void)
{
    unsigned int espera = I2C_TIMEOUT;

    while(!PIR1bits.SSPIF && --espera);  // tolera clock stretching del iAQ-Core

    if(!PIR1bits.SSPIF || PIR2bits.BCLIF)
    {
        PIR2bits.BCLIF = 0;
        i2c_error = 1;
    }
    PIR1bits.SSPIF = 0;
    return;
}

void i2c_init(void)
{
    TRISCbits.TRISC3 = 1;   // SCL y SDA como entradas: el MSSP las gobierna
    TRISCbits.TRISC4 = 1;
    SSPSTATbits.SMP = 1;    // slew rate desactivado (100 kHz)
    SSPSTATbits.CKE = 0;    // sin uso en I2C en el 886 (no hay niveles SMBus): RC3/RC4 exigen VIH 0,8*VDD
    SSPADD = SMA_I2C_SSPADD;
    SSPCON = 0b00101000;    // SSPEN=1, maestro I2C, reloj = FOSC/(4*(SSPADD+1))
    SSPCON2 = 0;
    PIR1bits.SSPIF = 0;
    PIR2bits.BCLIF = 0;
    i2c_error = 0;
}

void i2c_start(void)
{
    if(i2c_error) return;
    SSPCON2bits.SEN = 1;
    wait_MSSP(); //Wait to complete
    return;
}

void i2c_stop(void)
{
    if(i2c_error) return;
    SSPCON2bits.PEN = 1;
    wait_MSSP(); //Wait to complete
    return;
}

void i2c_rstart(void)
{
    if(i2c_error) return;
    SSPCON2bits.RSEN = 1;
    wait_MSSP(); //Wait to complete
    return;
}

unsigned char i2c_write(unsigned char I2C_data)
{
    if(i2c_error) return 0;
    SSPBUF = I2C_data;
    wait_MSSP(); //Wait to complete
    if(i2c_error) return 0;
    return((unsigned char)!SSPCON2bits.ACKSTAT);  //Returns 1 if byte is acknowledge
}

// master_ack = 1 => acknowledge. master_ack = 0 => not acknowledge
// Master must start (or restart) comunications first and send
// address with the lower bit set.
unsigned char i2c_read(char master_ack)
{
    unsigned char I2C_data;

    if(i2c_error) return 0;
    SSPCON2bits.RCEN = 1;
    wait_MSSP(); // Wait for data

    I2C_data = SSPBUF; // It is necessary to read the buffer for SCL progress
    if(i2c_error) return 0;

    if(master_ack)
        SSPCON2bits.ACKDT = 0;
    else
        SSPCON2bits.ACKDT = 1;

    SSPCON2bits.ACKEN = 1;
    wait_MSSP();
    return(I2C_data);
}

unsigned char i2c_bus_ok(void)
{
    return (unsigned char)!i2c_error;
}

// shortcut: no genera 9 pulsos de SCL para liberar un esclavo que retenga SDA;
// añadirlo si en pruebas aparece el bus bloqueado tras un reset a mitad de lectura.
void i2c_recover(void)
{
    SSPCONbits.SSPEN = 0;
    SSPCON2 = 0;
    PIR1bits.SSPIF = 0;
    PIR2bits.BCLIF = 0;
    SSPCONbits.SSPEN = 1;
    i2c_error = 0;
}
