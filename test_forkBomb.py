#!/usr/bin/env python3
import os
import sys
import time

for _ in range(25):
    pid = os.fork()
    if pid == 0:
        time.sleep(2)
        os._exit(0)

while True:
    try:
        os.wait()
    except ChildProcessError:
        break

sys.exit(0)
