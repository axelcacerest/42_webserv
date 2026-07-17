#!/usr/bin/env python3
import time
import sys

time.sleep(2)
sys.stdout.write("Content-Type: text/plain\r\n\r\n")
sys.stdout.write("CGI finished executing!\n")
