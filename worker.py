"""Run this on the second machine (System 2):  python worker.py [port]"""
import socket
import sys

from common import recv_msg, send_msg, multiply

port = int(sys.argv[1]) if len(sys.argv) > 1 else 5000

server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
server.bind(("0.0.0.0", port))   # listen on all network interfaces
server.listen()
print(f"Worker listening on port {port} ... (Ctrl+C to stop)")

while True:
    conn, addr = server.accept()
    with conn:
        job = recv_msg(conn)                       # {"rows": [...], "B": [...]}
        print(f"Got {len(job['rows'])} rows from {addr[0]}, computing...")
        partial = multiply(job["rows"], job["B"])  # (rows x 20)
        send_msg(conn, {"result": partial})
        print("Result sent back.")