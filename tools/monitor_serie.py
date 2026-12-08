#!/usr/bin/env python3
"""Monitor serie en vivo del ESP32 (sin librerías extra).

Uso:  python3 tools/monitor_serie.py            (busca el puerto solo)
      python3 tools/monitor_serie.py /dev/cu.usbserial-110
Escribe b, s o l + Enter para probar buzzer, servo o LEDs con el programa de diagnóstico.
Ctrl+C para salir.
"""
import glob, os, select, sys, termios, time

VERDE, ROJO, AMARILLO, AZUL, NEGRITA, FIN = "\033[92m", "\033[91m", "\033[93m", "\033[96m", "\033[1m", "\033[0m"


def buscar_puerto():
    for patron in ("/dev/cu.usbserial*", "/dev/cu.wchusb*", "/dev/cu.SLAB*", "/dev/ttyUSB*"):
        p = sorted(glob.glob(patron))
        if p:
            return p[0]
    return None


def abrir(puerto):
    fd = os.open(puerto, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    a = termios.tcgetattr(fd)
    a[0] = 0; a[1] = 0; a[2] = termios.CS8 | termios.CREAD | termios.CLOCAL; a[3] = 0
    a[4] = a[5] = termios.B115200
    termios.tcsetattr(fd, termios.TCSANOW, a)
    return fd


def pintar(linea):
    t = time.strftime("%H:%M:%S")
    if "NO RESPONDE" in linea or "NO DETECTADO" in linea or "ALARMA" in linea:
        color = ROJO
    elif "[TARJETA]" in linea or "Acceso permitido" in linea:
        color = NEGRITA + VERDE
    elif " OK" in linea or "listo" in linea:
        color = VERDE
    elif "[PUERTA]" in linea:
        color = AMARILLO
    elif linea.startswith("[BUZZER]") or linea.startswith("[SERVO]") or linea.startswith("[LED]"):
        color = AZUL
    else:
        color = ""
    print(f"\033[90m{t}{FIN}  {color}{linea}{FIN}", flush=True)


def main():
    puerto = sys.argv[1] if len(sys.argv) > 1 else buscar_puerto()
    if not puerto:
        print(ROJO + "No encuentro el ESP32. Conéctalo por USB y vuelve a correr esto." + FIN)
        sys.exit(1)
    try:
        fd = abrir(puerto)
    except OSError as e:
        print(ROJO + f"No puedo abrir {puerto}: {e}. Cierra el Arduino IDE (Cmd+Q)." + FIN)
        sys.exit(1)
    print(NEGRITA + f"Escuchando {puerto} a 115200 · Ctrl+C para salir" + FIN)
    resto = b""
    try:
        while True:
            r, _, _ = select.select([fd, sys.stdin], [], [], 0.3)
            if sys.stdin in r:
                os.write(fd, sys.stdin.readline().strip().encode())
            if fd in r:
                try:
                    resto += os.read(fd, 4096)
                except (BlockingIOError, OSError):
                    pass
                *lineas, resto = resto.split(b"\n")
                for l in lineas:
                    l = l.decode("utf-8", "replace").strip()
                    if l and not set(l) <= {"-"}:
                        pintar(l)
    except KeyboardInterrupt:
        print("\nListo, monitor cerrado.")
    finally:
        os.close(fd)


if __name__ == "__main__":
    main()
