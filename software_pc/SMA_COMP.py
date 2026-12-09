#!/usr/bin/env python3
"""SMA-COMP: interfaz de escritorio para SMA_LAMP.X (PIC16F886).
Uso: python3 SMA_COMP.py | python3 SMA_COMP.py --test
Dependencia de comunicación: pyserial. Interfaz: Tkinter.
"""
import argparse
import time
from datetime import datetime

BAUD = 9600
CABECERA = 0xAA
# SMA_LENGTH_MODE=0 del firmware: longitud = número de bytes de datos.
LONGITUD_RX = {0x00: 1, 0x01: 2, 0x02: 2, 0x03: 2, 0x06: 1}
LONGITUD_TX = {0x04: 1, 0x05: 4}
SENSORES = {
    0x00: ('Nivel de ruido', '', 1),
    0x01: ('Luminosidad', 'lx', 5),
    0x02: ('Concentración de CO₂', 'ppm', 5),
    0x03: ('Humedad relativa', '%', 5),
    0x06: ('Temperatura', '°C', 5),
}


def construir_trama(comando, datos):
    """Codifica un comando de actuadores según protocolo.c."""
    datos = bytes(datos)
    if LONGITUD_TX.get(comando) != len(datos):
        raise ValueError('Comando o longitud incorrectos')
    if comando == 0x04 and datos[0] > 100:
        raise ValueError('Ventilador: 0–100 %')
    if comando == 0x05 and datos[3] > 31:
        raise ValueError('Brillo: 0–31')
    return bytes((CABECERA, len(datos), comando)) + datos + b'\x00\x00'


def interpretar_sensor(comando, datos):
    """Los valores de dos bytes son enteros sin signo, big-endian."""
    if LONGITUD_RX.get(comando) != len(datos):
        raise ValueError('Comando de sensor o longitud incorrectos')
    valor = int.from_bytes(datos, 'big')
    if comando == 0x02:
        if valor == 0xFFFF:
            return "Sensor calentándose"
        if valor == 0xFFFE:
            return "Medición no disponible"
    if comando == 0:
        if valor > 2:
            raise ValueError('Categoría de ruido no válida')
        return ('Bajo', 'Intermedio', 'Alto')[valor]
    if comando == 3 and valor > 100:
        raise ValueError('Humedad fuera de rango')
    return f'{valor} {SENSORES[comando][1]}'


class Parser:
    """Reensambla tramas partidas y recupera sincronismo ante errores."""
    def __init__(self):
        self.buffer = bytearray()
        self.invalidas = 0
        self.descartados = 0
        self.ultimo_rx = None

    def feed(self, datos=b'', ahora=None):
        ahora = time.monotonic() if ahora is None else ahora
        if self.buffer and self.ultimo_rx is not None and ahora - self.ultimo_rx > .25:
            self.invalidas += 1
            self.descartados += len(self.buffer)
            self.buffer.clear()
        if datos:
            self.buffer.extend(datos)
            self.ultimo_rx = ahora
        tramas = []
        while self.buffer:
            if self.buffer[0] != CABECERA:
                self.descartados += 1
                del self.buffer[0]
                continue
            if len(self.buffer) < 2:
                break
            longitud = self.buffer[1]
            if longitud not in (1, 2):
                self.invalidas += 1
                del self.buffer[0]
                continue
            if len(self.buffer) < 3:
                break
            comando = self.buffer[2]
            if LONGITUD_RX.get(comando) != longitud:
                self.invalidas += 1
                del self.buffer[0]
                continue
            total = longitud + 5
            if len(self.buffer) < total:
                break
            trama = bytes(self.buffer[:total])
            if trama[-2:] != b'\x00\x00':
                self.invalidas += 1
                del self.buffer[0]
                continue
            del self.buffer[:total]
            tramas.append((comando, trama[3:-2], trama))
        return tramas


def hexstr(datos):
    return datos.hex(' ').upper()


def ejecutar_gui():
    import tkinter as tk
    from tkinter import ttk, colorchooser, messagebox
    from tkinter.scrolledtext import ScrolledText
    try:
        import serial
        from serial.tools import list_ports
    except ImportError:
        root = tk.Tk()
        root.withdraw()
        messagebox.showerror('Falta pyserial', 'Instala pyserial con: python3 -m pip install pyserial')
        root.destroy()
        return 1

    class Aplicacion:
        def __init__(self, root):
            self.root = root
            self.ser = None
            self.parser = Parser()
            self.rx_bytes = self.tx_bytes = self.tramas_rx = self.tramas_tx = 0
            self.errores_datos = 0
            self.ultimo_sensor = {}
            self.ultimo_valido = None
            self.cerrando = False
            root.title('SMA-COMP | Monitor y control de la lámpara')
            root.geometry('920x740')
            root.minsize(720, 650)
            root.columnconfigure(0, weight=1)
            root.rowconfigure(4, weight=1)
            estilo = ttk.Style(root)
            estilo.configure('Titulo.TLabel', font=('TkDefaultFont', 18, 'bold'))
            estilo.configure('Valor.TLabel', font=('TkDefaultFont', 15, 'bold'))

            cab = ttk.Frame(root, padding=(14, 12, 14, 2))
            cab.grid(row=0, column=0, sticky='ew')
            ttk.Label(cab, text='SMA-COMP', style='Titulo.TLabel').pack(anchor='w')
            ttk.Label(cab, text='Monitorización ambiental · Control de iluminación y ventilación').pack(anchor='w')

            conn = ttk.LabelFrame(root, text='Conexión UART', padding=10)
            conn.grid(row=1, column=0, sticky='ew', padx=14, pady=6)
            conn.columnconfigure(1, weight=1)
            ttk.Label(conn, text='Puerto').grid(row=0, column=0, padx=(0, 7))
            self.puerto = tk.StringVar()
            self.combo = ttk.Combobox(conn, textvariable=self.puerto, width=20)
            self.combo.grid(row=0, column=1, sticky='ew')
            ttk.Button(conn, text='Actualizar', command=self.actualizar_puertos).grid(row=0, column=2, padx=5)
            self.boton_con = ttk.Button(conn, text='Conectar', command=self.conmutar)
            self.boton_con.grid(row=0, column=3, padx=(0, 5))
            ttk.Label(conn, text='9600 · 8N1 · Sin flujo').grid(row=0, column=4)
            self.estado = tk.StringVar(value='Desconectado')
            ttk.Label(conn, textvariable=self.estado).grid(row=1, column=0, columnspan=5, sticky='w', pady=(8, 0))

            sensores = ttk.LabelFrame(root, text='Variables ambientales', padding=10)
            sensores.grid(row=2, column=0, sticky='ew', padx=14, pady=6)
            self.valores = {}
            self.estados = {}
            for i, (cmd, (nombre, _, periodo)) in enumerate(SENSORES.items()):
                fila, col = divmod(i, 3)
                sensores.columnconfigure(col, weight=1)
                panel = ttk.Frame(sensores, padding=(6, 4))
                panel.grid(row=fila, column=col, sticky='nsew')
                ttk.Label(panel, text=nombre).pack(anchor='w')
                self.valores[cmd] = tk.StringVar(value='—')
                ttk.Label(panel, textvariable=self.valores[cmd], style='Valor.TLabel').pack(anchor='w')
                self.estados[cmd] = tk.StringVar(value=f'Sin datos · periodo {periodo} s')
                ttk.Label(panel, textvariable=self.estados[cmd]).pack(anchor='w')

            act = ttk.LabelFrame(root, text='Ajuste de actuadores', padding=10)
            act.grid(row=3, column=0, sticky='ew', padx=14, pady=6)
            act.columnconfigure(1, weight=1)
            self.rgb = [tk.IntVar(value=255) for _ in range(3)]
            self.brillo = tk.IntVar(value=16)
            self.fan = tk.IntVar(value=0)
            led = ttk.Frame(act)
            led.grid(row=0, column=0, columnspan=3, sticky='ew')
            for i, letra in enumerate('RGB'):
                ttk.Label(led, text=letra).pack(side='left', padx=(0, 4))
                ttk.Spinbox(led, from_=0, to=255, textvariable=self.rgb[i], width=5, command=self.vista_color).pack(side='left', padx=(0, 9))
                self.rgb[i].trace_add('write', lambda *_: self.vista_color())
            self.muestra = tk.Label(led, text='    ', bg='#FFFFFF', relief='solid', bd=1)
            self.muestra.pack(side='left', padx=4)
            ttk.Button(led, text='Elegir color', command=self.elegir_color).pack(side='left', padx=4)
            ttk.Label(act, text='Brillo (0–31)').grid(row=1, column=0, sticky='w', pady=(6, 0))
            tk.Scale(act, from_=0, to=31, orient='horizontal', variable=self.brillo, resolution=1, highlightthickness=0).grid(row=1, column=1, sticky='ew')
            self.boton_led = ttk.Button(act, text='Enviar LED', command=self.enviar_led, state='disabled')
            self.boton_led.grid(row=1, column=2, padx=(8, 0))
            ttk.Label(act, text='Ventilador (%)').grid(row=2, column=0, sticky='w')
            tk.Scale(act, from_=0, to=100, orient='horizontal', variable=self.fan, resolution=1, highlightthickness=0).grid(row=2, column=1, sticky='ew')
            self.boton_fan = ttk.Button(act, text='Enviar ventilador', command=self.enviar_fan, state='disabled')
            self.boton_fan.grid(row=2, column=2, padx=(8, 0))
            ttk.Label(act, text='Los valores de los controles son solicitudes; el PIC no devuelve confirmación.').grid(row=3, column=0, columnspan=3, sticky='w')

            monitor = ttk.LabelFrame(root, text='Monitor UART hexadecimal', padding=8)
            monitor.grid(row=4, column=0, sticky='nsew', padx=14, pady=(6, 12))
            monitor.columnconfigure(0, weight=1)
            monitor.rowconfigure(1, weight=1)
            barra = ttk.Frame(monitor)
            barra.grid(row=0, column=0, sticky='ew', pady=(0, 6))
            self.contadores = tk.StringVar(value='RX: 0 B | TX: 0 B | Tramas RX: 0 | Errores: 0')
            ttk.Label(barra, textvariable=self.contadores).pack(side='left')
            ttk.Button(barra, text='Limpiar monitor', command=self.limpiar).pack(side='right')
            self.logbox = ScrolledText(monitor, height=8, wrap='word', font=('TkFixedFont', 10), state='disabled')
            self.logbox.grid(row=1, column=0, sticky='nsew')
            self.actualizar_puertos()
            self.log('INFO', 'Selecciona el puerto FTDI. Cierra Minicom antes de conectar.')
            root.protocol('WM_DELETE_WINDOW', self.cerrar)
            root.after(40, self.poll)

        def log(self, tipo, texto):
            hora = datetime.now().strftime('%H:%M:%S.%f')[:-3]
            self.logbox.configure(state='normal')
            self.logbox.insert('end', f'{hora}  {tipo:<5} {texto}\n')
            lineas = int(self.logbox.index('end-1c').split('.')[0])
            if lineas > 1500:
                self.logbox.delete('1.0', '201.0')
            self.logbox.see('end')
            self.logbox.configure(state='disabled')

        def limpiar(self):
            self.logbox.configure(state='normal')
            self.logbox.delete('1.0', 'end')
            self.logbox.configure(state='disabled')

        def actualizar_puertos(self):
            try:
                puertos = sorted(p.device for p in list_ports.comports())
                self.combo['values'] = puertos
                if not self.puerto.get() and puertos:
                    preferidos = [p for p in puertos if 'ttyUSB' in p or 'usbserial' in p]
                    self.puerto.set((preferidos or puertos)[0])
            except Exception as exc:
                self.log('ERROR', str(exc))

        def conmutar(self):
            if self.ser is not None:
                self.desconectar()
                return
            puerto = self.puerto.get().strip()
            if not puerto:
                messagebox.showwarning('Puerto', 'Selecciona o escribe el puerto serie.')
                return
            try:
                opciones = dict(port=puerto, baudrate=BAUD, bytesize=serial.EIGHTBITS,
                                parity=serial.PARITY_NONE, stopbits=serial.STOPBITS_ONE,
                                timeout=0, write_timeout=.2, xonxoff=False, rtscts=False, dsrdtr=False)
                # Exclusividad en sistemas POSIX (evita abrirlo junto a Minicom si coopera).
                import os
                if os.name == 'posix':
                    opciones['exclusive'] = True
                self.ser = serial.Serial(**opciones)
            except (serial.SerialException, OSError, ValueError) as exc:
                self.log('ERROR', str(exc))
                messagebox.showerror('No se pudo abrir el puerto', f'{exc}\n\nCierra Minicom y revisa el puerto y sus permisos.')
                return
            self.parser = Parser()
            self.rx_bytes = self.tx_bytes = self.tramas_rx = self.tramas_tx = self.errores_datos = 0
            self.ultimo_valido = None
            self.ultimo_sensor.clear()
            for cmd in SENSORES:
                self.valores[cmd].set('—')
            self.combo.configure(state='disabled')
            self.boton_con.configure(text='Desconectar')
            for b in (self.boton_led, self.boton_fan):
                b.configure(state='normal')
            self.log('INFO', f'Puerto abierto: {puerto}, {BAUD} 8N1. No se envían comandos automáticamente.')
            self.estado.set('Puerto abierto · esperando datos del PIC')

        def desconectar(self, motivo='Desconectado'):
            if self.ser is not None:
                try:
                    self.ser.close()
                except (serial.SerialException, OSError):
                    pass
            self.ser = None
            self.combo.configure(state='normal')
            self.boton_con.configure(text='Conectar')
            for b in (self.boton_led, self.boton_fan):
                b.configure(state='disabled')
            self.estado.set(motivo)
            self.log('INFO', motivo + ' · se conservan las últimas lecturas')

        def vista_color(self):
            try:
                valores = [v.get() for v in self.rgb]
                if all(0 <= v <= 255 for v in valores) and hasattr(self, 'muestra'):
                    self.muestra.configure(bg='#%02X%02X%02X' % tuple(valores))
            except tk.TclError:
                pass

        def elegir_color(self):
            _, color = colorchooser.askcolor(color=self.muestra.cget('bg'), parent=self.root)
            if color:
                for i, variable in enumerate(self.rgb):
                    variable.set(int(color[1+2*i:3+2*i], 16))

        def enviar_led(self):
            try:
                trama = construir_trama(0x05, [v.get() for v in self.rgb] + [self.brillo.get()])
            except (tk.TclError, ValueError, OverflowError) as exc:
                messagebox.showwarning('Valores incorrectos', f'RGB 0–255; brillo 0–31.\n{exc}')
                return
            self.enviar(trama)

        def enviar_fan(self):
            self.enviar(construir_trama(0x04, [self.fan.get()]))

        def enviar(self, trama):
            if self.ser is None:
                return
            try:
                n = self.ser.write(trama)
                self.tx_bytes += n
                if n != len(trama):
                    raise serial.SerialException('Escritura incompleta')
                self.tramas_tx += 1
                self.log('TX', hexstr(trama) + ' · enviado al puerto, sin ACK del PIC')
            except (serial.SerialException, OSError) as exc:
                self.log('ERROR', str(exc))
                self.desconectar('Error de escritura UART')

        def poll(self):
            if self.cerrando:
                return
            ahora = time.monotonic()
            if self.ser is not None:
                try:
                    datos = self.ser.read(min(self.ser.in_waiting, 4096))
                    if datos:
                        self.rx_bytes += len(datos)
                        self.log('RX', hexstr(datos))
                    errores_antes = self.parser.invalidas
                    for cmd, payload, trama in self.parser.feed(datos, ahora):
                        try:
                            valor = interpretar_sensor(cmd, payload)
                        except ValueError as exc:
                            self.errores_datos += 1
                            self.log('ERROR', f'{exc}: {hexstr(trama)}')
                            continue
                        self.tramas_rx += 1
                        self.ultimo_valido = ahora
                        self.ultimo_sensor[cmd] = ahora
                        self.valores[cmd].set(valor)
                        self.log('OK', f'{SENSORES[cmd][0]}: {valor} · {hexstr(trama)}')
                    if self.parser.invalidas > errores_antes:
                        self.log('ERROR', 'Trama inválida o incompleta; resincronizando.')
                except (serial.SerialException, OSError) as exc:
                    self.log('ERROR', str(exc))
                    self.desconectar('Puerto perdido o error de lectura')
            if self.ser is not None:
                if self.ultimo_valido is None:
                    estado = 'Puerto abierto · ' + ('bytes recibidos, sin tramas válidas' if self.rx_bytes else 'sin bytes del PIC')
                elif ahora - self.ultimo_valido > 3:
                    estado = 'Puerto abierto · sin tramas recientes del PIC'
                else:
                    estado = 'Comunicación activa · tramas válidas recibidas'
                self.estado.set(estado)
            for cmd, (_, _, periodo) in SENSORES.items():
                ultimo = self.ultimo_sensor.get(cmd)
                if ultimo is None:
                    texto = f'Sin datos · periodo {periodo} s'
                else:
                    edad = max(0, int(ahora - ultimo))
                    texto = ('Actual' if self.ser is not None and edad <= periodo * 3 else 'Último dato') + f' · hace {edad} s'
                self.estados[cmd].set(texto)
            self.contadores.set(f'RX: {self.rx_bytes} B | TX: {self.tx_bytes} B | Tramas RX: {self.tramas_rx} | Errores: {self.parser.invalidas + self.errores_datos} | Descartados: {self.parser.descartados} B')
            self.root.after(40, self.poll)

        def cerrar(self):
            self.cerrando = True
            if self.ser is not None:
                self.desconectar()
            self.root.destroy()

    root = tk.Tk()
    Aplicacion(root)
    root.mainloop()
    return 0


def pruebas():
    """Pruebas del protocolo sin necesidad de conectar el PIC ni usar pyserial."""
    import unittest
    class Pruebas(unittest.TestCase):
        def test_ventilador(self):
            self.assertEqual(construir_trama(4, [50]), bytes.fromhex('AA 01 04 32 00 00'))
        def test_led(self):
            self.assertEqual(construir_trama(5, [255, 0, 0, 16]), bytes.fromhex('AA 04 05 FF 00 00 10 00 00'))
        def test_limites(self):
            for cmd, datos in [(4, [101]), (5, [0,0,0,32]), (5, [1]), (4, [-1]), (5,[256,0,0,0])]:
                with self.assertRaises(ValueError):
                    construir_trama(cmd, datos)
        def test_sensores(self):
            for cmd, h, esperado in [(0,'02','Alto'), (1,'012C','300 lx'), (2,'03E8','1000 ppm'), (3,'0037','55 %'), (6,'19','25 °C')]:
                datos = bytes.fromhex(h)
                trama = bytes([0xAA, len(datos), cmd]) + datos + b'\0\0'
                self.assertEqual(Parser().feed(trama), [(cmd, datos, trama)])
                self.assertEqual(interpretar_sensor(cmd, datos), esperado)
        def test_fragmentacion(self):
            p = Parser()
            trama = bytes.fromhex('AA 02 01 01 AA 00 00')
            for b in trama[:-1]:
                self.assertEqual(p.feed(bytes([b])), [])
            self.assertEqual(p.feed(trama[-1:]), [(1, b'\x01\xAA', trama)])
        def test_varias_tramas(self):
            p = Parser()
            trama = bytes.fromhex('AA 01 00 01 00 00')
            self.assertEqual(len(p.feed(trama * 4)), 4)
        def test_recuperacion(self):
            p = Parser()
            mala = bytes.fromhex('99 AA 01 00 02 01 00 AA 09 AA 01 04 00 00 00')
            buena = bytes.fromhex('AA 01 06 19 00 00')
            self.assertEqual(p.feed(mala + buena), [(6, b'\x19', buena)])
            self.assertGreaterEqual(p.invalidas, 3)
        def test_timeout(self):
            p = Parser()
            p.feed(b'\xAA\x02\x01', ahora=1)
            self.assertEqual(p.feed(ahora=1.3), [])
            self.assertEqual(p.invalidas, 1)
            self.assertEqual(len(p.feed(bytes.fromhex('AA 01 00 00 00 00'), ahora=1.4)), 1)
        def test_valores_invalidos(self):
            with self.assertRaises(ValueError): interpretar_sensor(0,b'\x03')
            with self.assertRaises(ValueError): interpretar_sensor(3,b'\x00\x65')
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(Pruebas)
    return 0 if unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful() else 1


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--test', action='store_true', help='Ejecutar pruebas del protocolo sin hardware')
    args = parser.parse_args()
    raise SystemExit(pruebas() if args.test else ejecutar_gui())
