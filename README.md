# C version: Single vs Two-System Matrix Multiplication (20 x 20)

This folder contains the C implementation of the uploaded Python project.

## Files

- `common.h` — shared constants, socket declarations, matrix and network helpers.
- `common.c` — shared socket communication and matrix multiplication functions.
- `worker.c` — System 2 server. Receives a block of matrix rows, multiplies it by B, and sends the partial result back.
- `main.c` — System 1 coordinator. Calculates the single-system result, distributes work, merges results, and compares timings.

## Compile

### Linux / macOS

Open a terminal in this folder:

```bash
gcc -std=c11 -O2 main.c common.c -o main
gcc -std=c11 -O2 worker.c common.c -o worker
```

### Windows (MinGW-w64)

```bash
gcc -std=c11 -O2 main.c common.c -o main.exe -lws2_32
gcc -std=c11 -O2 worker.c common.c -o worker.exe -lws2_32
```

## Run on two computers

1. Put all four C files (`main.c`, `worker.c`, `common.c`, `common.h`) in the appropriate folders on both computers.
2. Connect both computers to the same Wi-Fi/LAN.
3. On System 2, find its local IP address (`ipconfig` on Windows, `ip a` on Linux).
4. Allow incoming TCP connections on port 5000 in System 2's firewall.
5. Start the worker on System 2:

   Linux/macOS: `./worker`

   Windows: `worker.exe`

   A custom port can be supplied, for example `./worker 5001`.

6. Start the coordinator on System 1, using System 2's IP:

   Linux/macOS: `./main 192.168.1.15`

   Windows: `main.exe 192.168.1.15`

   For a custom port: `./main 192.168.1.15:5001`

## Two workers

Start a worker on each remote computer, then run:

```bash
./main 192.168.1.15:5000 192.168.1.16:5000
```

With one worker, System 1 calculates the first 10 rows while System 2 calculates the last 10. With two workers, each worker calculates one half. The two-worker requests are sent one after another in this C version.

## Test on one computer

Open two terminals. In the first, run `./worker`. In the second, run:

```bash
./main 127.0.0.1
```

## Network protocol

The C version uses a small binary TCP protocol instead of Python's JSON messages. Each integer is sent as a 32-bit network-byte-order value. A request contains the number of rows, that block of A, and the complete B matrix. The response contains the number of result rows and the partial result matrix. Both programs must use this C version of the protocol; it is not wire-compatible with the original Python programs.

## Note about generated matrices and timings

The C version uses a deterministic C pseudo-random generator so both runs use the same matrices. Its generated values are not intended to match Python's `random` module exactly. Timing is measured with the standard C `clock()` function; network timing results can vary by machine and compiler.
