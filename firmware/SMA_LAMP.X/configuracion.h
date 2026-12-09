/* 
 * File:   configuracion.h
 * Author: daniel Alonso Hernandez Gallardo
 *
 * Created on December 8, 2026, 8:58 PM
 */

#ifndef CONFIGURACION_H
#define	CONFIGURACION_H

typedef struct
{
    unsigned char ventilador;
    unsigned char rojo;
    unsigned char verde;
    unsigned char azul;
    unsigned char brillo;
} Configuracion;
unsigned char Configuracion_CalcularXOR(const Configuracion *config);
void Configuracion_Cargar(Configuracion *config);
void Configuracion_Guardar(const Configuracion *config);
#endif	/* CONFIGURACION_H */

