#!/usr/bin/env python3
import sys

with open("prueba_disco.bin", "wb") as f:
    for _ in range(4096):
        f.write(b"\x00" * 1024)
        f.flush()

sys.exit(0)
