/*
 * Coordinator (System 1).
 *
 * One worker:  System 1 calculates rows 0-9; worker calculates rows 10-19.
 * Two workers: worker 1 calculates rows 0-9; worker 2 calculates rows 10-19.
 *
 * Usage:
 *   main 192.168.1.15
 *   main 192.168.1.15:5000
 *   main 192.168.1.15:5000 192.168.1.16:5000
 */
#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int parse_address(const char *text, char *host, size_t host_size,
                         char *port, size_t port_size) {
    const char *colon = strrchr(text, ':');
    size_t host_len;
    if (colon != NULL) {
        host_len = (size_t)(colon - text);
        if (host_len == 0 || host_len >= host_size) return 0;
        strncpy(host, text, host_len);
        host[host_len] = '\0';
        snprintf(port, port_size, "%s", colon + 1);
    } else {
        snprintf(host, host_size, "%s", text);
        snprintf(port, port_size, "%d", DEFAULT_PORT);
    }
    return host[0] != '\0' && port[0] != '\0';
}

static socket_t connect_to_worker(const char *address) {
    char host[256], port[32];
    struct addrinfo hints, *result = NULL, *rp;
    socket_t sock = INVALID_SOCKET;

    if (!parse_address(address, host, sizeof(host), port, sizeof(port))) {
        fprintf(stderr, "Invalid worker address: %s\n", address);
        return INVALID_SOCKET;
    }

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(host, port, &hints, &result) != 0) {
        fprintf(stderr, "Could not resolve worker: %s\n", address);
        return INVALID_SOCKET;
    }

    for (rp = result; rp != NULL; rp = rp->ai_next) {
        sock = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (sock == INVALID_SOCKET) continue;
        if (connect(sock, rp->ai_addr, (int)rp->ai_addrlen) == 0) break;
        CLOSE_SOCKET(sock);
        sock = INVALID_SOCKET;
    }
    freeaddrinfo(result);

    if (sock == INVALID_SOCKET)
        fprintf(stderr, "Could not connect to worker %s\n", address);
    return sock;
}

static int remote_multiply(const char *address,
                           const int rows[N][N], int row_count,
                           const int B[N][N], int output[N][N]) {
    socket_t sock = connect_to_worker(address);
    uint32_t received_rows;
    int ok = 0;

    if (sock == INVALID_SOCKET) return 0;

    /* Request: row count, A row block, then complete B matrix. */
    if (send_u32(sock, (uint32_t)row_count) &&
        send_matrix(sock, rows, row_count) &&
        send_matrix(sock, B, N) &&
        recv_u32(sock, &received_rows) &&
        received_rows == (uint32_t)row_count &&
        recv_matrix(sock, output, row_count)) {
        ok = 1;
    } else {
        fprintf(stderr, "Network transfer failed for worker %s\n", address);
    }

    CLOSE_SOCKET(sock);
    return ok;
}

int main(int argc, char *argv[]) {
    int A[N][N], B[N][N], single[N][N], distributed[N][N];
    int top_rows[N][N] = {{0}}, bottom_rows[N][N] = {{0}};
    int top_result[N][N] = {{0}}, bottom_result[N][N] = {{0}};
    int half = N / 2, r, c, match = 1;
    clock_t start, end;
    double single_time, distributed_time;
    int worker_count;

    if (argc < 2 || argc > 3) {
        print_usage(argv[0]);
        return 1;
    }
    worker_count = argc - 1;

    if (!network_startup()) {
        fprintf(stderr, "Network initialization failed.\n");
        return 1;
    }

    make_matrices(A, B);

    start = clock();
    multiply(A, B, single, 0, N);
    end = clock();
    single_time = (double)(end - start) / CLOCKS_PER_SEC;

    start = clock();
    if (worker_count == 1) {
        /* Copy bottom half into a zero-based block for transmission. */
        for (r = 0; r < half; ++r)
            for (c = 0; c < N; ++c)
                bottom_rows[r][c] = A[r + half][c];

        multiply(A, B, top_result, 0, half);
        if (!remote_multiply(argv[1], bottom_rows, half, B, bottom_result)) {
            network_cleanup();
            return 1;
        }
    } else {
        for (r = 0; r < half; ++r) {
            for (c = 0; c < N; ++c) {
                top_rows[r][c] = A[r][c];
                bottom_rows[r][c] = A[r + half][c];
            }
        }
        if (!remote_multiply(argv[1], top_rows, half, B, top_result) ||
            !remote_multiply(argv[2], bottom_rows, half, B, bottom_result)) {
            network_cleanup();
            return 1;
        }
    }

    for (r = 0; r < half; ++r) {
        for (c = 0; c < N; ++c) {
            distributed[r][c] = top_result[r][c];
            distributed[r + half][c] = bottom_result[r][c];
        }
    }
    end = clock();
    distributed_time = (double)(end - start) / CLOCKS_PER_SEC;

    for (r = 0; r < N; ++r)
        for (c = 0; c < N; ++c)
            if (single[r][c] != distributed[r][c]) match = 0;

    printf("Results match        : %s\n", match ? "YES" : "NO");
    printf("Single-system time   : %.3f ms\n", single_time * 1000.0);
    printf("Distributed time     : %.3f ms\n", distributed_time * 1000.0);
    if (distributed_time > single_time && single_time > 0.0)
        printf("Distributed was %.1fx SLOWER (network overhead dominates)\n",
               distributed_time / single_time);
    else if (distributed_time > 0.0)
        printf("Distributed speed ratio: %.1fx\n", single_time / distributed_time);
    else
        printf("Distributed timing was below clock resolution.\n");

    network_cleanup();
    return match ? 0 : 2;
}
