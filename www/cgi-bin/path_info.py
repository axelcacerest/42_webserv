#!/usr/bin/env python3
# import os
#
# print("Content-type: text/html\n")
# print("Hello")
# print(f"GATEWAY_INTERFACE: {os.environ.get('GATEWAY_INTERFACE')}")
# print(f"SERVER_PROTOCOL: {os.environ.get('SERVER_PROTOCOL')}")
# print(f"SERVER_SOFTWARE: {os.environ.get('SERVER_SOFTWARE')}")
# print(f"REQUEST_METHOD: {os.environ.get('REQUEST_METHOD')}")
# print(f"QUERY_STRING: {os.environ.get('QUERY_STRING')}")
# print(f"REMOTE_ADDR: {os.environ.get('REMOTE_ADDR')}")
# print(f"SCRIPT_NAME: {os.environ.get('SCRIPT_NAME')}")
# print(f"SERVER_NAME: {os.environ.get('SERVER_NAME')}")
# print(f"SERVER_PORT: {os.environ.get('SERVER_PORT')}")

import os
import urllib.parse

# 1. Output the mandatory CGI response headers and blank line
print("Content-Type: text/plain\n")

# 2. Retrieve the raw QUERY_STRING environment variable set by the server
query_string = os.environ.get("QUERY_STRING", "")
print(f"Raw QUERY_STRING: {query_string}")

# 3. Parse the URL-encoded parameters into a dictionary
params = urllib.parse.parse_qs(query_string)

# 4. Extract individual values safely
name = params.get("name", ["Guest"])[0]
role = params.get("role", ["Standard"])[0]

print(f"Hello, {name}! Your permission role is: {role}")
