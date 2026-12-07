#!/usr/bin/env python3
"""Screenshot of the board's screen over serial, as a PNG.

  python3 tools/shot.py --port COM5 shot.png
  python3 tools/shot.py --port COM5 --cmd "TAP 140 390" --cmd "KNOB 2" feed.png

Each --cmd is a serial command sent first (KNOB, TAP, SWIPE... see the README's
serial console), waiting for its DONE. Then SHOT sends the canvas as last drawn.
The port opens with DTR and RTS released, so the board does not reset and keeps
what it shows. The transfer runs at --baud (921600 by default; the board goes
back to 115200 at the end), which the firmware's BAUD command switches to.
"""
import argparse
import struct
import sys
import time
import zlib

import serial


def wait_line(ser, expect, timeout=5):
    end = time.time() + timeout
    while time.time() < end:
        line = ser.readline().decode(errors='replace').strip()
        if line == expect:
            return True
        if line == 'ERR':
            return False
    return False


def command(ser, text, timeout=5):
    ser.reset_input_buffer()
    ser.write((text + '\n').encode())
    return wait_line(ser, 'DONE' if not text.startswith('BAUD') else 'OK', timeout)


def set_baud(ser, baud):
    if not command(ser, f'BAUD {baud}', 3):
        return False
    time.sleep(0.05)  # the board switches once "OK" has left its UART
    ser.baudrate = baud
    ser.reset_input_buffer()
    return True


def read_exact(ser, n, timeout):
    data = bytearray()
    end = time.time() + timeout
    while len(data) < n and time.time() < end:
        data += ser.read(n - len(data))
    return bytes(data)


def grab(ser, baud):
    """Sends SHOT and reads one frame; data is None if it came short."""
    ser.reset_input_buffer()
    ser.write(b'SHOT\n')
    head = ''
    end = time.time() + 5
    while not head.startswith('SHOT ') and time.time() < end:
        head = ser.readline().decode(errors='replace').strip()
    if not head.startswith('SHOT '):
        sys.exit('no SHOT header from the board')
    w, h = (int(v) for v in head.split()[1:3])
    data = read_exact(ser, w * h * 2, timeout=w * h * 2 * 12 / baud + 10)
    if len(data) != w * h * 2:
        return w, h, None
    wait_line(ser, 'DONE', 3)
    return w, h, data


def png(path, w, h, rgb565):
    rows = bytearray()
    for y in range(h):
        rows.append(0)  # filter: none
        row = rgb565[y * w * 2:(y + 1) * w * 2]
        for (v,) in struct.iter_unpack('<H', row):
            r, g, b = (v >> 11) & 31, (v >> 5) & 63, v & 31
            rows += bytes(((r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)))

    def chunk(kind, body):
        return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body))

    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n')
        f.write(chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)))
        f.write(chunk(b'IDAT', zlib.compress(bytes(rows), 9)))
        f.write(chunk(b'IEND', b''))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--port', required=True)
    ap.add_argument('--baud', type=int, default=921600)
    ap.add_argument('--cmd', action='append', default=[], help='serial command to send before the shot')
    ap.add_argument('--wait', type=float, default=0.6, help='seconds for the screen to redraw after the commands')
    ap.add_argument('out')
    args = ap.parse_args()

    ser = serial.Serial()
    ser.port = args.port
    ser.baudrate = 115200
    ser.timeout = 1
    ser.dtr = False  # released lines: no auto-reset into the bootloader or a reboot
    ser.rts = False
    ser.open()
    try:
        for c in args.cmd:
            if not command(ser, c):
                sys.exit(f'the board did not accept: {c}')
        time.sleep(args.wait)
        if args.baud != 115200 and not set_baud(ser, args.baud):
            sys.exit(f'the board did not accept BAUD {args.baud} (firmware too old?)')
        for attempt in range(3):  # at high rates the UART now and then drops a byte
            w, h, data = grab(ser, args.baud)
            if data:
                break
            print(f'short frame, retrying ({attempt + 1})')
            time.sleep(0.5)
        else:
            sys.exit('no complete frame from the board')
        png(args.out, w, h, data)
        print(f'{args.out} ({w}x{h})')
    finally:
        if args.baud != 115200:
            set_baud(ser, 115200)
        ser.close()


if __name__ == '__main__':
    main()
