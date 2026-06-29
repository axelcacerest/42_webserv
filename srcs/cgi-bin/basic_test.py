#!/usr/bin/env python3
import os
import sys

print("Content-Type: text/plain\r\n\r")
print("=== ENVIRONMENT VARIABLES ===")
print(f"REQUEST_METHOD: {os.environ.get('REQUEST_METHOD', '')}")
print(f"PATH_INFO: {os.environ.get('PATH_INFO', '')}")

print("\n=== STANDARD INPUT (BODY) ===")
os.write(2, b"begin to read from script\n")
body = sys.stdin.read()
print(body)
print("Body received from script")
