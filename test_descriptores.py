#!/usr/bin/env python3
import sys

fds = []
for _ in range(15):
    fds.append(open("/dev/null", "w"))

sys.exit(0)
