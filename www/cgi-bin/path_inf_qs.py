#!/usr/bin/env python3
import os
import urllib.parse

print("Content-Type: text/plain\n")

path_info = os.environ.get("PATH_INFO", "")

print(f"PATH_INFO: {path_info}")

query_string = os.environ.get("QUERY_STRING", "")
print(f"Raw QUERY_STRING: {query_string}")

params = urllib.parse.parse_qs(query_string)

name = params.get("name", ["Guest"])[0]
role = params.get("role", ["Standard"])[0]

print(f"Hello, {name}! Your permission role is: {role}")


# example request with curl:  curl -i "localhost:8080/cgi-bin/path_inf_qs.py/hello/this/is/path_info/until?name=Carlos&role=Pinguino"
