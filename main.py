"""
Coordinator (System 1).
Usage:  python main.py <worker_ip> [port]            -> local does rows 0-9, worker does rows 10-19
        python main.py <ip1>:<port1> <ip2>:<port2>   -> both halves sent to two workers
"""
import random
import socket
import sys
import threading
import time

from common import N, SEED, recv_msg, send_msg, multiply


def make_matrices():
    random.seed(SEED)
    A = [[random.randint(0, 9) for _ in range(N)] for _ in range(N)]
    B = [[random.randint(0, 9) for _ in range(N)] for _ in range(N)]
    return A, B


def parse(addr):
    host, _, port = addr.partition(":")
    return host, int(port) if port else 5000


def remote_multiply(addr, rows, B, out, key):
    host, port = parse(addr)
    with socket.create_connection((host, port), timeout=30) as s:
        send_msg(s, {"rows": rows, "B": B})
        out[key] = recv_msg(s)["result"]


def distributed(A, B, workers):
    half = N // 2
    top, bottom = A[:half], A[half:]
    out = {}
    threads = []
    if len(workers) == 1:
        # System 1 (this machine) does the top half, worker does the bottom half
        t = threading.Thread(target=remote_multiply, args=(workers[0], bottom, B, out, "bottom"))
        t.start(); threads.append(t)
        out["top"] = multiply(top, B)
    else:
        for w, rows, key in ((workers[0], top, "top"), (workers[1], bottom, "bottom")):
            t = threading.Thread(target=remote_multiply, args=(w, rows, B, out, key))
            t.start(); threads.append(t)
    for t in threads:
        t.join()
    return out["top"] + out["bottom"]          # merge: 10x20 + 10x20 -> 20x20


def main():
    if len(sys.argv) < 2:
        print(__doc__); sys.exit(1)
    args = sys.argv[1:]
    if len(args) == 2 and args[1].isdigit():      # "<ip> <port>"
        workers = [f"{args[0]}:{args[1]}"]
    else:                                          # "<ip>" or "<ip1:port> <ip2:port>"
        workers = args[:2]
    A, B = make_matrices()

    # --- Single system ---
    t0 = time.perf_counter()
    single = multiply(A, B)
    single_time = time.perf_counter() - t0

    # --- Two systems (time includes connect, transfer, compute, merge) ---
    t0 = time.perf_counter()
    dist = distributed(A, B, workers)
    dist_time = time.perf_counter() - t0

    print(f"Results match        : {single == dist}")
    print(f"Single-system time   : {single_time * 1000:.3f} ms")
    print(f"Distributed time     : {dist_time * 1000:.3f} ms")
    if dist_time > single_time:
        print(f"Distributed was {dist_time / single_time:.1f}x SLOWER (network overhead dominates)")
    else:
        print(f"Distributed was {single_time / dist_time:.1f}x faster")


if __name__ == "__main__":
    main()