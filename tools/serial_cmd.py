#!/usr/bin/env python3
"""Send one command to the frame and print what comes back (standard library only)."""
import glob
import os
import sys
import termios
import time
import tty


def main():
    if len(sys.argv) < 2:
        sys.exit("usage: serial_cmd.py COMMAND [SECONDS]")
    # Older firmware answers this with secrets.
    if any("GET_CONFIG" in arg for arg in sys.argv[1:]):
        sys.exit("refusing GET_CONFIG")
    command = sys.argv[1]
    seconds = float(sys.argv[2]) if len(sys.argv) > 2 else 3
    ports = glob.glob("/dev/cu.usbmodem*")
    if len(ports) != 1:
        sys.exit(f"expected one serial port, found {ports}")

    fd = os.open(ports[0], os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    try:
        tty.setraw(fd)
        attrs = termios.tcgetattr(fd)
        attrs[4] = attrs[5] = termios.B115200
        termios.tcsetattr(fd, termios.TCSANOW, attrs)
        time.sleep(0.5)
        os.write(fd, (command + "\n").encode())
        end = time.time() + seconds
        while time.time() < end:
            try:
                chunk = os.read(fd, 4096)
            except BlockingIOError:
                time.sleep(0.1)
                continue
            sys.stdout.write(chunk.decode(errors="replace"))
            sys.stdout.flush()
    finally:
        os.close(fd)


if __name__ == "__main__":
    main()
