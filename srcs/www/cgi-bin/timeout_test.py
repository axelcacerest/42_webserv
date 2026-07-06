#!/usr/bin/env python3
import time
import sys

print("Content-Type: text/plain\r\n\r\n", end="")
sys.stdout.flush()

print("Starting timeout test...", flush=True)

for i in range(60):
    time.sleep(1)
    print(f"Slept {i + 1}s...", flush=True)

print("\nDone, the server timeout CGI error.", flush=True)
