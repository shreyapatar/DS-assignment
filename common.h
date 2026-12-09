#ifndef COMMON_H
#define COMMON_H

#ifndef _WIN32
#define _POSIX_C_SOURCE 200112L
#endif

#include <stdint.h>
#include <stddef.h>

#define N 20
#define DEFAULT_PORT 5000

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    typedef SOCKET socket_t;
    #define CLOSE_SOCKET closesocket
    #define SOCKET_ERROR_CODE WSAGetLastError()
#else
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <netdb.h>
    #include <arpa/inet.h>
    #include <netinet/in.h>
    #include <unistd.h>
    typedef int socket_t;
    #define INVALID_SOCKET (-1)
    #define SOCKET_ERROR (-1)
    #define CLOSE_SOCKET close
    #define SOCKET_ERROR_CODE 0
#endif

int network_startup(void);
void network_cleanup(void);
int send_all(socket_t sock, const void *buffer, size_t length);
int recv_all(socket_t sock, void *buffer, size_t length);
int send_u32(socket_t sock, uint32_t value);
int recv_u32(socket_t sock, uint32_t *value);
int send_matrix(socket_t sock, const int matrix[N][N], int rows);
int recv_matrix(socket_t sock, int matrix[N][N], int rows);
void make_matrices(int A[N][N], int B[N][N]);
void multiply(const int A[N][N], const int B[N][N],
              int result[N][N], int start_row, int row_count);
void print_usage(const char *program);

#endif
