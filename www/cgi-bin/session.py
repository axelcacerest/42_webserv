#!/usr/bin/env python3
import os

print("Content-Type: text/html\r\n\r")
print("<html><body>")
print("<h1>Session Test Page</h1>")

# Read the cookie that your C++ server assigned!
cookie_header = os.environ.get("HTTP_COOKIE", "No cookie found")

print(f"<p>Your server passed this to the backend: <b>{cookie_header}</b></p>")

if "session_id=" in cookie_header:
    print("<p style='color: green;'>✅ You are securely tracked by the C++ SessionManager!</p>")
else:
    print("<p style='color: red;'>❌ No session found.</p>")

print("</body></html>")
