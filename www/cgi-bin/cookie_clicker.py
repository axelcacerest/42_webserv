#!/usr/bin/env python3
import os
import json
import sys

# Function to extract the session_id assigned by the C++ server
def get_session_id():
    cookie_header = os.environ.get("HTTP_COOKIE", "")
    for cookie in cookie_header.split(";"):
        cookie = cookie.strip()
        if cookie.startswith("session_id="):
            return cookie.split("=")[1]
    return "unknown_session"

# We use a JSON file in the same directory to store everyone's scores permanently
DB_FILE = "scores.json"

def load_scores():
    try:
        with open(DB_FILE, "r") as f:
            return json.load(f)
    except (FileNotFoundError, json.JSONDecodeError):
        return {}

def save_scores(scores):
    with open(DB_FILE, "w") as f:
        json.dump(scores, f)

# 1. Identify the user
session_id = get_session_id()

# 2. Load the database
scores = load_scores()
score = scores.get(session_id, 0)

# 3. Handle the click! (If it's a POST request)
method = os.environ.get("REQUEST_METHOD", "GET")
if method == "POST":
    score += 1
    scores[session_id] = score
    save_scores(scores)

# 4. Render the beautiful UI
print("Content-Type: text/html\r\n\r")

html = f"""<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>CGI Cookie Clicker</title>
    <style>
        body {{
            background: linear-gradient(135deg, #1e3c72 0%, #2a5298 100%);
            font-family: 'Inter', 'Segoe UI', sans-serif;
            color: white;
            text-align: center;
            height: 100vh;
            display: flex;
            flex-direction: column;
            justify-content: center;
            align-items: center;
            margin: 0;
            overflow: hidden;
        }}
        .container {{
            background: rgba(255, 255, 255, 0.1);
            backdrop-filter: blur(15px);
            border-radius: 20px;
            padding: 50px 80px;
            box-shadow: 0 8px 32px 0 rgba(0, 0, 0, 0.37);
            border: 1px solid rgba(255, 255, 255, 0.18);
        }}
        h1 {{ 
            font-size: 2.5em; 
            margin-bottom: 0; 
            letter-spacing: 1px;
            text-transform: uppercase;
        }}
        .score {{ 
            font-size: 6em; 
            font-weight: 900; 
            color: #ffeb3b; 
            margin: 10px 0; 
            text-shadow: 0 0 20px rgba(255,235,59,0.4); 
        }}
        .cookie-btn {{
            background: none;
            font-size: 150px;
            line-height: 1;
            width: 250px;
            height: 250px;
            border: none;
            cursor: pointer;
            transition: transform 0.1s cubic-bezier(0.175, 0.885, 0.32, 1.275), filter 0.2s;
            outline: none;
            margin-top: 20px;
            filter: drop-shadow(0 10px 10px rgba(0,0,0,0.5));
        }}
        .cookie-btn:hover {{
            filter: drop-shadow(0 15px 15px rgba(0,0,0,0.6)) brightness(1.1);
            transform: scale(1.05);
        }}
        .cookie-btn:active {{ 
            transform: scale(0.85); 
            filter: drop-shadow(0 5px 5px rgba(0,0,0,0.8));
        }}
        .session-info {{ 
            margin-top: 40px; 
            font-size: 0.9em; 
            opacity: 0.6; 
            background: rgba(0,0,0,0.3);
            padding: 10px 20px;
            border-radius: 50px;
        }}
        .session-info span {{
            color: #4CAF50;
            font-family: monospace;
            font-weight: bold;
        }}
    </style>
</head>
<body>
    <div class="container">
        <h1>Cookie Clicker</h1>
        <div class="score">{score}</div>
        <form method="POST" action="/cgi-bin/cookie_clicker.py">
            <button class="cookie-btn" type="submit" aria-label="Click Cookie">🍪</button>
        </form>
        <div class="session-info">
            Tracking Session: <span>{session_id[:12]}...</span>
        </div>
    </div>
</body>
</html>
"""

print(html)
