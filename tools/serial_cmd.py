#!/usr/bin/env python3
"""Send one command to the frame and print what comes back (standard library only).

--keys sends GET_CONFIG and prints only the names of the settings it returns.
"""
import glob
import json
import os
import sys
import termios
import time
import tty


def config_keys(received):
    # Old firmware puts secrets in this reply, so never print any of it.
    for line in received.split(b"\n")[:-1]:
        try:
            config = json.loads(line)
        except ValueError:
            continue
        if isinstance(config, dict):
            return sorted(config)
    return None


def main():
    if len(sys.argv) < 2:
        sys.exit("usage: serial_cmd.py COMMAND [SECONDS] | --keys [SECONDS]")
    if any("GET_CONFIG" in arg for arg in sys.argv[1:]):
        sys.exit("refusing GET_CONFIG: use --keys")
    keys_only = sys.argv[1] == "--keys"
    command = "GET_CONFIG" if keys_only else sys.argv[1]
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
        received = b""
        while time.time() < end:
            try:
                chunk = os.read(fd, 4096)
            except BlockingIOError:
                time.sleep(0.1)
                continue
            if keys_only:
                received += chunk
                keys = config_keys(received)
                if keys is not None:
                    print("\n".join(keys))
                    return
            else:
                sys.stdout.write(chunk.decode(errors="replace"))
                sys.stdout.flush()
        if keys_only:
            sys.exit(f"no settings reply ({len(received)} bytes received, not shown)")
    finally:
        os.close(fd)


if __name__ == "__main__":
    main()
