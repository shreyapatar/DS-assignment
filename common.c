#include "common.h"
#include <stdio.h>
#include <string.h>

int network_startup(void) {
#ifdef _WIN32
    WSADATA data;
    return WSAStartup(MAKEWORD(2, 2), &data) == 0;
#else
    return 1;
#endif
}

void network_cleanup(void) {
#ifdef _WIN32
    WSACleanup();
#endif
}

int send_all(socket_t sock, const void *buffer, size_t length) {
    const char *p = (const char *)buffer;
    while (length > 0) {
#ifdef _WIN32
        int sent = send(sock, p, (int)length, 0);
#else
        ssize_t sent = send(sock, p, length, 0);
#endif
        if (sent <= 0) return 0;
        p += sent;
        length -= (size_t)sent;
    }
    return 1;
}

int recv_all(socket_t sock, void *buffer, size_t length) {
    char *p = (char *)buffer;
    while (length > 0) {
#ifdef _WIN32
        int received = recv(sock, p, (int)length, 0);
#else
        ssize_t received = recv(sock, p, length, 0);
#endif
        if (received <= 0) return 0;
        p += received;
        length -= (size_t)received;
    }
    return 1;
}

int send_u32(socket_t sock, uint32_t value) {
    uint32_t network_value = htonl(value);
    return send_all(sock, &network_value, sizeof(network_value));
}

int recv_u32(socket_t sock, uint32_t *value) {
    uint32_t network_value;
    if (!recv_all(sock, &network_value, sizeof(network_value))) return 0;
    *value = ntohl(network_value);
    return 1;
}

/* Matrix elements are sent as 32-bit integers in network byte order. */
int send_matrix(socket_t sock, const int matrix[N][N], int rows) {
    int r, c;
    for (r = 0; r < rows; ++r) {
        for (c = 0; c < N; ++c) {
            if (!send_u32(sock, (uint32_t)matrix[r][c])) return 0;
        }
    }
    return 1;
}

int recv_matrix(socket_t sock, int matrix[N][N], int rows) {
    int r, c;
    uint32_t value;
    for (r = 0; r < rows; ++r) {
        for (c = 0; c < N; ++c) {
            if (!recv_u32(sock, &value)) return 0;
            matrix[r][c] = (int32_t)value;
        }
    }
    return 1;
}

/* A small deterministic generator: both matrices are identical on every run. */
void make_matrices(int A[N][N], int B[N][N]) {
    uint32_t state = 42u;
    int r, c;
    for (r = 0; r < N; ++r) {
        for (c = 0; c < N; ++c) {
            state = state * 1664525u + 1013904223u;
            A[r][c] = (int)((state >> 16) % 10u);
        }
    }
    for (r = 0; r < N; ++r) {
        for (c = 0; c < N; ++c) {
            state = state * 1664525u + 1013904223u;
            B[r][c] = (int)((state >> 16) % 10u);
        }
    }
}

void multiply(const int A[N][N], const int B[N][N],
              int result[N][N], int start_row, int row_count) {
    int r, c, k;
    for (r = start_row; r < start_row + row_count; ++r) {
        for (c = 0; c < N; ++c) {
            int sum = 0;
            for (k = 0; k < N; ++k) sum += A[r][k] * B[k][c];
            result[r][c] = sum;
        }
    }
}

void print_usage(const char *program) {
    printf("Usage: %s <worker_ip[:port]> [second_worker_ip[:port]]\n", program);
    printf("Default worker port: %d\n", DEFAULT_PORT);
}
