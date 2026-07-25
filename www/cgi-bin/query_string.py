#!/usr/bin/env python3
import os
import urllib.parse

print("Content-Type: text/plain\n")

query_string = os.environ.get("QUERY_STRING", "")
print(f"Raw QUERY_STRING: {query_string}")

params = urllib.parse.parse_qs(query_string)

name = params.get("name", ["Guest"])[0]
role = params.get("role", ["Standard"])[0]

print(f"Hello, {name}! Your permission role is: {role}")
