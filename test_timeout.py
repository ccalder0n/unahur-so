#!/usr/bin/env python3
import sys
import time

print("Iniciando prueba de timeout...", flush=True)
time.sleep(10)
print("No hubo corte por timeout", flush=True)
sys.exit(0)
