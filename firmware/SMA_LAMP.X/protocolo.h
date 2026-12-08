/* 
 * File:   protocolo.h
 * Author: Hernandez Gallardo Daniel Alonso
 *
 * Created on December 7, 2026, 8:25 PM
 */

#ifndef PROTOCOLO_H
#define	PROTOCOLO_H

#define CMD_VENTILADOR 0x04
#define CMD_LEDS       0x05

typedef struct
{
    unsigned char comando;
    unsigned char datos[4];
} OrdenUART;

unsigned char Protocolo_RecibirByte(unsigned char byte, OrdenUART *orden);
#endif	/* PROTOCOLO_H */

