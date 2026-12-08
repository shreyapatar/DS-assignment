# Single vs Two-System Matrix Multiplication (20x20), Python sockets

Files: `common.py` (helpers), `worker.py` (System 2), `main.py` (System 1 + comparison).
Python 3.7+, no extra packages.

## Setup
1. Put all 3 files in the same folder on both machines. Connect both to the same Wi-Fi/LAN.
2. On System 2, find its IP: `ipconfig` (Windows) or `ip a` / `ifconfig` (Linux/macOS), e.g. 192.168.1.15.
3. Allow port 5000 through System 2's firewall (Windows: allow Python when prompted).
4. On System 2: `python worker.py` (or `python worker.py 5000`)
5. On System 1: `python main.py 192.168.1.15` (or `python main.py 192.168.1.15 5000`)

Two workers instead: `python main.py 192.168.1.15:5000 192.168.1.16:5000`

Test on one PC: run `python worker.py` in one terminal and `python main.py 127.0.0.1` in another.