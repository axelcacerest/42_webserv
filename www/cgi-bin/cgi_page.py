#!/usr/bin/env python3
import os
import sys

print("Content-Type: text/html\r\n\r")
body = sys.stdin.read()
print("<!DOCTYPE html>")
print("<html>")
print("<body>")
print("<title>GCI Webpage</title>")
print("<h1>Webserv CGI webpage</h1>")
print("</body>")
print("</html>")