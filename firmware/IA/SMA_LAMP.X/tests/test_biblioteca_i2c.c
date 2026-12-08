#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "i2c.h"
#include "i2c-v2.h"
static unsigned int nstart,nstop,nrestart,nwrite,nread,nrec;
static uint8_t written[16];
static char ack_log[8];
static uint8_t next_data[8];
static uint8_t next_idx;
void i2c_init(void) {}
void i2c_start(void){nstart++;}
void i2c_stop(void){nstop++;}
void i2c_rstart(void){nrestart++;}
unsigned char i2c_write(unsigned char d){written[nwrite++]=d;return 1;}
unsigned char i2c_read(char a){ack_log[nread++]=a;return next_data[next_idx++];}
unsigned char i2c_bus_ok(void){return 1;}
void i2c_recover(void){nrec++;}
static void reset(void){nstart=nstop=nrestart=nwrite=nread=nrec=0;next_idx=0;}
int main(void){
    uint16_t value=0;
    uint8_t arr[3];
    reset();next_data[0]=0x34;next_data[1]=0x12;
    assert(i2c_read_reg16_le(0x10,0x04,&value));
    assert(value==0x1234);
    assert(nstart==1&&nrestart==1&&nstop==1);
    assert(nwrite==3&&written[0]==0x20&&written[1]==0x04&&written[2]==0x21);
    assert(nread==2&&ack_log[0]==i2c_ack&&ack_log[1]==i2c_nack);
    reset();next_data[0]=0x01;next_data[1]=0xC2;next_data[2]=0x00;
    assert(i2c_read_bytes(0x5A,arr,3));
    assert(nwrite==1&&written[0]==0xB5); /* solo lectura iAQ */
    assert(nstart==1&&nrestart==0&&nstop==1);
    assert(nread==3&&ack_log[2]==i2c_nack&&nrec==0);
    assert(arr[0]==1&&arr[1]==0xC2&&arr[2]==0);
    printf("OK: VEML7700 por biblioteca i2c-v2 y iAQ-Core solo lectura\n");
    return 0;
}
