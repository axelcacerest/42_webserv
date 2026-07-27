#!/usr/bin/env python3
import os

print("Content-Type: text/plain\n")

print("=== Environment Variables ===")
for key, value in sorted(os.environ.items()):
    print(f"{key}={value}")