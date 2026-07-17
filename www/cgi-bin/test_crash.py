import socket

s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
s.connect(("127.0.0.1", 3001))

request = b"GET /slow.py HTTP/1.1\r\nHost: localhost\r\n\r\n"
s.sendall(request)

s.close()
print("Client disconnected abruptly!")