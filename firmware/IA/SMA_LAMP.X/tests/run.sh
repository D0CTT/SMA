#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
echo '[1/3] Protocolo y sensores'
gcc -std=c99 -Wall -Wextra -Werror -Iinclude -o /tmp/sma_host_proto tests/test_host.c src/protocolo.c src/sensores.c
/tmp/sma_host_proto
echo '[2/3] Actuadores'
gcc -std=c99 -Wall -Wextra -Werror -Iinclude -o /tmp/sma_host_act tests/test_actuadores_host.c src/actuadores.c
/tmp/sma_host_act
echo '[3/3] Temporizacion + UART (registros simulados)'
gcc -std=c99 -Wall -Wextra -Werror -Itests/xc_stub -Iinclude -o /tmp/sma_host_hw tests/test_tmr_uart_host.c tests/xc_stub/xc_mock.c src/temporizacion.c src/uart.c
/tmp/sma_host_hw
echo 'Sintaxis de todos los .c (registros PIC simulados)'
gcc -std=c99 -Wno-unknown-pragmas -Wno-main -Wall -Wextra -Werror -Itests/xc_stub -Iinclude -fsyntax-only src/*.c

echo '[4/5] SK9822 usa la interfaz SPI docente'
gcc -std=c99 -Wall -Wextra -Werror -Itests/xc_stub -Iinclude -o /tmp/sma_spi_docente tests/test_biblioteca_spi.c tests/xc_stub/xc_mock.c src/sk9822.c
/tmp/sma_spi_docente
echo '[5/5] Controlador I2C alto nivel usa la interfaz docente'
gcc -std=c99 -Wall -Wextra -Werror -Iinclude -o /tmp/sma_i2c_docente tests/test_biblioteca_i2c.c src/i2c.c
/tmp/sma_i2c_docente
