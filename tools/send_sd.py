#!/usr/bin/env python3
"""Envia los sprites empaquetados a la SD de la placa por USB.

  python3 tools/send_sd.py                  # envia tools/sdcard/mons/*.bin
  python3 tools/send_sd.py --port /dev/cu.usbmodem101
  python3 tools/send_sd.py --ls             # lista lo que hay en la SD
  python3 tools/send_sd.py --port COM5 --baud 921600
      # boards with a USB-UART bridge (ESP32-P4 Knob): 115200 takes about an hour
"""
import argparse
import glob
import os
import sys
import time
import serial

def find_port():
    ports = glob.glob('/dev/cu.usbmodem*')
    if not ports:
        sys.exit("no encuentro la placa (/dev/cu.usbmodem*)")
    return ports[0]

def wait_line(ser, expect, timeout=10):
    end = time.time() + timeout
    while time.time() < end:
        line = ser.readline().decode(errors='replace').strip()
        if not line:
            continue
        print(f"  placa: {line}")
        if line == expect:
            return True
        if line == 'ERR':
            return False
    return False

def set_baud(ser, baud, timeout=15):
    """Asks the board for another serial rate (BAUD command) and follows it.

    Retries for `timeout` seconds: opening the port can reset the board, and it
    ignores commands until it has booted. Returns False if it never answers OK.
    """
    end = time.time() + timeout
    while time.time() < end:
        ser.reset_input_buffer()
        ser.write(f"BAUD {baud}\n".encode())
        if wait_line(ser, 'OK', 2):
            time.sleep(0.05)  # the board switches once "OK" has left its UART
            ser.baudrate = baud
            ser.reset_input_buffer()
            return True
    return False

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--port')
    ap.add_argument('--ls', action='store_true')
    ap.add_argument('--baud', type=int, default=115200,
                    help='transfer rate (BAUD command); 921600 on the ESP32-P4 Knob')
    args = ap.parse_args()

    port = args.port or find_port()
    print(f"puerto {port}")
    ser = serial.Serial(port, 115200, timeout=1)
    time.sleep(1.5)
    ser.reset_input_buffer()

    if args.baud != 115200:
        if not set_baud(ser, args.baud):
            sys.exit(f"the board did not accept BAUD {args.baud} (firmware too old?)")
        print(f"baud {args.baud}")
    try:
        send(ser, args)
    finally:
        if args.baud != 115200:
            set_baud(ser, 115200, timeout=5)

def send(ser, args):
    if args.ls:
        ser.write(b'LS\n')
        wait_line(ser, 'DONE', 5)
        return

    files = sorted(glob.glob(os.path.join(os.path.dirname(__file__), 'sdcard', 'mons', '*.bin')))
    if not files:
        sys.exit("no hay .bin; ejecuta antes tools/pack_pmd.py")

    for path in files:
        size = os.path.getsize(path)
        name = f"mons/{os.path.basename(path)}"
        print(f"-> {name} ({size/1024:.0f} KB)")
        ser.write(f"PUT {name} {size}\n".encode())
        if not wait_line(ser, 'OK', 5):
            print("   la placa no acepto el PUT, sigo con el siguiente")
            continue
        t0 = time.time()
        ok = True
        with open(path, 'rb') as f:
            while chunk := f.read(2048):
                ser.write(chunk)
                # espera el ack '#' del bloque
                ack = ''
                while ack not in ('#', 'ERR'):
                    ack = ser.readline().decode(errors='replace').strip()
                    if ack == '':
                        ok = False
                        break
                if not ok or ack == 'ERR':
                    ok = False
                    break
        if ok and wait_line(ser, 'DONE', 30):
            kbs = size / 1024 / max(0.01, time.time() - t0)
            print(f"   ok ({kbs:.0f} KB/s)")
        else:
            print("   fallo la transferencia")
    print("listo")

if __name__ == '__main__':
    main()
