
# DS-assignment
## Single vs Two-System Matrix Multiplication (20x20)

Distributed Matrix Multiplication Assignment using Python sockets.

### Project Files
- `common.py` – Helper functions.
- `worker.py` – System 2 (Worker).
- `main.py` – System 1 (Main program and comparison).

### Requirements
- Python 3.7 or later.
- No additional packages required.

### Setup and Execution

1. Keep all three Python files in the same folder on both systems.
2. Connect both systems to the same Wi-Fi or LAN.
3. On System 2, find its IP address.
4. Allow port 5000 through the firewall if required.
5. Run the worker on System 2:

```bash
python worker.py
```

6. Run the main program on System 1:

```bash
python main.py <SYSTEM_2_IP>
```

### Testing on One Computer

Open two terminals.

Terminal 1:
```bash
python worker.py
```

Terminal 2:
```bash
python main.py 127.0.0.1
```
