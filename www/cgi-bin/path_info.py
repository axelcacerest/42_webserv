#!/usr/bin/env python3
import os

print("Content-Type: text/plain\n")

path_info = os.environ.get("PATH_INFO", "")

print(f"PATH_INFO: {path_info}")
