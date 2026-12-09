/*
 * Worker (System 2). Listens for matrix multiplication jobs.
 *
 * Usage: worker [port]
 * Default port: 5000
 */
#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[]) {
    int port = DEFAULT_PORT;
    socket_t server;

    if (argc > 2) {
        fprintf(stderr, "Usage: %s [port]\n", argv[0]);
        return 1;
    }
    if (argc == 2) {
        port = atoi(argv[1]);
        if (port < 1 || port > 65535) {
            fprintf(stderr, "Port must be between 1 and 65535.\n");
            return 1;
        }
    }

    if (!network_startup()) {
        fprintf(stderr, "Network initialization failed.\n");
        return 1;
    }

    server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == INVALID_SOCKET) {
        fprintf(stderr, "Could not create server socket.\n");
        network_cleanup();
        return 1;
    }

    {
        int reuse = 1;
        setsockopt(server, SOL_SOCKET, SO_REUSEADDR,
                   (const char *)&reuse, sizeof(reuse));
    }

    {
        struct sockaddr_in address;
        memset(&address, 0, sizeof(address));
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_ANY);
        address.sin_port = htons((unsigned short)port);

        if (bind(server, (struct sockaddr *)&address, sizeof(address)) == SOCKET_ERROR) {
            fprintf(stderr, "Bind failed. Check whether port %d is already in use.\n", port);
            CLOSE_SOCKET(server);
            network_cleanup();
            return 1;
        }
    }

    if (listen(server, 5) == SOCKET_ERROR) {
        fprintf(stderr, "Listen failed.\n");
        CLOSE_SOCKET(server);
        network_cleanup();
        return 1;
    }

    printf("Worker listening on port %d ... (Ctrl+C to stop)\n", port);

    for (;;) {
        struct sockaddr_storage client_address;
#ifdef _WIN32
        int address_length = sizeof(client_address);
#else
        socklen_t address_length = sizeof(client_address);
#endif
        socket_t client = accept(server, (struct sockaddr *)&client_address,
                                 &address_length);
        if (client == INVALID_SOCKET) {
            fprintf(stderr, "Accept failed; continuing.\n");
            continue;
        }

        {
            uint32_t row_count;
            int rows[N][N] = {{0}}, B[N][N] = {{0}}, result[N][N] = {{0}};
            char client_ip[128] = "unknown";

            getnameinfo((struct sockaddr *)&client_address, address_length,
                        client_ip, sizeof(client_ip), NULL, 0, NI_NUMERICHOST);

            if (recv_u32(client, &row_count) &&
                row_count > 0 && row_count <= N &&
                recv_matrix(client, rows, (int)row_count) &&
                recv_matrix(client, B, N)) {
                printf("Received %u rows from %s; computing...\n",
                       row_count, client_ip);
                multiply(rows, B, result, 0, (int)row_count);
                if (send_u32(client, row_count) &&
                    send_matrix(client, result, (int)row_count)) {
                    printf("Result sent back.\n");
                } else {
                    printf("Failed to send result.\n");
                }
            } else {
                printf("Invalid or incomplete job from %s.\n", client_ip);
            }
        }
        CLOSE_SOCKET(client);
    }

    /* Unreachable in normal operation. */
    CLOSE_SOCKET(server);
    network_cleanup();
    return 0;
}
