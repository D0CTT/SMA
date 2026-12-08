# Integración del módulo de sensores (ADC, I²C y sensores)

Este módulo adquiere los cinco sensores de SMA-LAMP y entrega las medidas ya convertidas
a unidades. No usa interrupciones: el flujo principal llama a sus funciones cuando vence
cada periodo.

## Estado (5 de diciembre de 2026)

| Comprobación | Estado |
|---|---|
| Lógica de `sensores.c` (test en PC con gcc) | Superada |
| Nombres de registros y bits contra la cabecera oficial `pic16f886.h` (DFP 1.9.176) | Correctos |
| Compilación con XC8 en MPLAB X | **Pendiente**: hacerla al integrar |
| Ensayo de este código en la placa | **Pendiente**. La placa ya leyó el VEML7700 con otro programa de prueba |
| Temperatura y humedad | **Desactivadas** hasta medir la ganancia del CA (ver «Opciones») |

## Archivos

| Archivo | Contenido |
|---|---|
| `include/sma_config.h` | Frecuencia del cristal, canales ADC, ajuste del I²C y opciones de compilación |
| `src/adc.c`, `include/adc.h` | Configuración del ADC y lectura de un canal |
| `src/i2c-v2.c`, `include/i2c-v2.h` | Biblioteca I²C del profesor, adaptada con tiempo máximo de espera y recuperación |
| `src/i2c.c`, `include/i2c.h` | Transacciones completas: leer *n* bytes y leer o escribir un registro de 16 bits |
| `src/sensores.c`, `include/sensores.h` | Ruido, LM35, HIH-4000, VEML7700 e iAQ-Core |
| `tests/test_sensores.c` | Test para el PC. **No añadirlo a MPLAB**: tiene su propio `main` |

## Cómo añadirlo al proyecto de MPLAB X

1. Añadir los cuatro `.c` de `src/` a *Source Files*.
2. Añadir `SMA_LAMP/include` a las rutas de cabeceras del compilador
   (*Project Properties → XC8 Compiler → Include directories*).
3. Compilar **solo nuestra** `i2c-v2.c`. La original de `CodigoProfe/` no debe estar en el
   proyecto, porque definen las mismas funciones.

## Uso desde el flujo principal

```c
#include "sensores.h"

sensores_init();                         /* una vez, al arrancar, antes de habilitar interrupciones */

/* cada 10 ms */
sensores_procesar_ruido();

/* cada 1 s */
uint8_t ruido;
if (sensores_ruido_maximo_segundo(&ruido)) {
    /* enviar trama 0x00 con ruido (0 bajo, 1 medio, 2 alto) */
}

/* cada 5 s */
mediciones_t m;
sensores_muestrear_cinco_segundos(&m);
if (m.validos & MED_LUZ)  { /* trama 0x01 con m.luz_lx      (lx, 2 bytes)  */ }
if (m.validos & MED_ECO2) { /* trama 0x02 con m.eco2_ppm    (ppm, 2 bytes) */ }
if (m.validos & MED_HUM)  { /* trama 0x03 con m.humedad_pct (%, 2 bytes)   */ }
if (m.validos & MED_TEMP) { /* trama 0x06 con m.temperatura_c (ºC, 1 byte) */ }
```

- **Enviar solo lo marcado en `validos`.** Un campo sin su bit no es una medida.
- `m.estado_co2` indica si el iAQ-Core se está calentando (`IAQ_CALENTANDO`), unos 5 minutos
  tras el encendido (ENC-20). El protocolo no tiene trama para el estado; mientras tanto
  simplemente no se envía la `0x02`.
- El orden de bytes de los valores de 2 bytes debe acordarse con SMA-COMP. El módulo
  entrega `uint16_t`; la trama la forma comunicación.

## Requisitos para el resto del firmware

### `sma_config.h` (Carlos)
Fusionar su contenido con el `sma_config.h` común. No debe haber dos archivos con ese nombre.
`_XTAL_FREQ` tiene que estar definido antes de usar `__delay_us`.

### Bits de configuración (Carlos)
- `FOSC = HS`: el PIC trabaja con el cristal externo de 7,3728 MHz.
- `LVP = OFF`: **obligatorio**. RB3 no está conectado en la placa y, según la hoja técnica,
  con LVP activado y RB3 al aire el PIC puede entrar en modo programación.

### Registros compartidos (todos)
- `adc_init()` deja AN0–AN2 como analógicos y **todo lo demás como digital** (`ANSELH = 0`,
  que también deja RB1 y RB2 listos para los LEDs). Nadie debe escribir `ANSEL = 0` después.
- RC3 (SCL) y RC4 (SDA) deben seguir como entradas: el MSSP las gobierna. La UART y el PWM
  deben cambiar `TRISC` **bit a bit** (`TRISCbits.TRISC2 = 0;`), no con `TRISC = ...`.
- El MSSP queda ocupado por el I²C. Los LEDs SK9822 van por SPI por software en RB1 y RB2.

### Interrupciones (Carlos)
La ISR no debe tocar `SSPIF` ni `BCLIF`, ni habilitar `SSPIE`: el I²C los consulta en el
bucle principal. Tampoco hay que llamar a ninguna función de este módulo desde la ISR.

### Tiempos
- Lectura de ruido: unos 70 µs.
- Bloque de 5 s: normalmente alrededor de 1 ms. Si un sensor I²C no responde, cada
  transacción se corta a los ~20 ms nominales, así que el bloque puede llegar a 20–40 ms
  y saltarse alguna muestra de ruido. Es aceptable siempre que los avisos del temporizador
  no se pierdan.

## Opciones (`sma_config.h`)

| Opción | Valor | Significado |
|---|---|---|
| `SMA_BUS_3V3_VALIDADO` | 1 | Bus I²C activo: probado en la placa (SDA/SCL ≈ 4,5 V, lectura del VEML7700) |
| `SMA_CONVERSION_ANALOGICA_VALIDADA` | 0 | Temperatura y humedad desactivadas hasta medir la ganancia del CA. Mientras esté a 0 no se envían las tramas `0x03` ni `0x06` |

## Asignación de pines

| Señal | Pin del PIC | Conector |
|---|---|---|
| Ruido | RA0/AN0 | J7-1 |
| Humedad (HIH-4000) | RA1/AN1 | J7-2 |
| Temperatura (LM35) | RA2/AN2 | J7-3 |
| SCL | RC3 | J4-2 |
| SDA | RC4 | J4-1 |

Direcciones I²C: VEML7700 `0x10`, iAQ-Core `0x5A`. **Al iAQ-Core no se le escribe nunca**:
según su hoja técnica, una escritura puede dejarlo incomunicado.

## Primera prueba en la placa

1. Compilar en MPLAB X y programar la placa.
2. Comprobar que arranca con el cristal. Si la UART funciona a 9600 baudios, el reloj es correcto.
3. Comprobar que llegan el ruido cada segundo y la luminosidad cada 5 s.
4. Esperar unos 5 minutos y comprobar que empieza a llegar el CO₂.
5. Cualquier fallo: avisar a Biao con lo que se ve en el terminal.

## Prueba en el PC

```sh
cd SMA_LAMP/tests
gcc -Wall -Wextra -I../include -DSMA_CONVERSION_ANALOGICA_VALIDADA=1 \
    test_sensores.c ../src/sensores.c && ./a.out
```
