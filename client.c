/*
 * client.c - RemoteShell TCP Client
 *
 * Connects to the RemoteShell TCP server, sends user commands,
 * and prints the command output until the <<END>> marker arrives.
 */

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "colors.h"

#define BUF_SIZE 1024
#define END_MARKER "<<END>>"
#define MARKER_LEN 7
#define NO_OUT_MSG "[no output]"
#define NO_OUT_LEN 11

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <server_ip> <port>\n", argv[0]);
        return 1;
    }

    const char *server_ip = argv[1];
    int port = atoi(argv[2]);
    if (port <= 0 || port > 65535) {
        fprintf(stderr, C_RED "Error: Invalid port number: %s" C_RESET "\n", argv[2]);
        return 1;
    }

    /* 1. Create TCP socket */
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        fprintf(stderr, C_RED "Error: socket: %s" C_RESET "\n", strerror(errno));
        return 1;
    }

    /* 2. Configure server address and connect */
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons((uint16_t)port);
    server_addr.sin_addr.s_addr = inet_addr(server_ip);
    if (server_addr.sin_addr.s_addr == INADDR_NONE) {
        fprintf(stderr, C_RED "Error: Invalid IP address: %s" C_RESET "\n", server_ip);
        close(sock);
        return 1;
    }

    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        fprintf(stderr, C_RED "Error: connect: %s" C_RESET "\n", strerror(errno));
        close(sock);
        return 1;
    }

    printf(C_CYAN "Connected to RemoteShell server" C_RESET "\n");

    /* 3. Interactive command loop */
    char cmd[BUF_SIZE];
    while (1) {
        printf(C_GREEN "remoteshell> " C_RESET);
        fflush(stdout);

        if (fgets(cmd, sizeof(cmd), stdin) == NULL) {
            break;
        }

        /* Strip trailing newline/carriage return */
        cmd[strcspn(cmd, "\r\n")] = '\0';
        if (cmd[0] == '\0') {
            continue;
        }

        if (send(sock, cmd, strlen(cmd), 0) < 0) {
            fprintf(stderr, C_RED "Error: send: %s" C_RESET "\n", strerror(errno));
            break;
        }

        if (strcmp(cmd, "exit") == 0) {
            break;
        }

        /* 4. Read response until <<END>> marker arrives */
        char resp[BUF_SIZE];
        size_t len = 0;
        size_t total_printed = 0;
        int last_char = '\n';

        while (1) {
            ssize_t n = recv(sock, resp + len, sizeof(resp) - 1 - len, 0);
            if (n == 0) {
                if (len > 0) {
                    fwrite(resp, 1, len, stdout);
                }
                fprintf(stderr, "\n" C_RED "Error: Server disconnected." C_RESET "\n");
                close(sock);
                return 0;
            }
            if (n < 0) {
                fprintf(stderr, C_RED "Error: recv: %s" C_RESET "\n", strerror(errno));
                close(sock);
                return 1;
            }

            len += (size_t)n;
            resp[len] = '\0';

            char *end = strstr(resp, END_MARKER);
            if (end != NULL) {
                size_t out_len = (size_t)(end - resp);
                if (total_printed == 0 && out_len == NO_OUT_LEN &&
                    memcmp(resp, NO_OUT_MSG, NO_OUT_LEN) == 0) {
                    printf(C_GREY NO_OUT_MSG C_RESET "\n");
                } else {
                    if (out_len > 0) {
                        fwrite(resp, 1, out_len, stdout);
                        last_char = (unsigned char)resp[out_len - 1];
                    }
                    if (last_char != '\n') {
                        putchar('\n');
                    }
                }
                fflush(stdout);
                break;
            }

            /* Hold back if response might be "[no output]<<END>>" */
            if (total_printed == 0 &&
                strncmp(resp, NO_OUT_MSG, len < NO_OUT_LEN ? len : NO_OUT_LEN) == 0 &&
                len < NO_OUT_LEN + MARKER_LEN) {
                continue;
            }

            /* Flush safe prefix, keeping (MARKER_LEN - 1) bytes in case marker is split */
            if (len > MARKER_LEN - 1) {
                size_t safe_len = len - (MARKER_LEN - 1);
                fwrite(resp, 1, safe_len, stdout);
                total_printed += safe_len;
                last_char = (unsigned char)resp[safe_len - 1];
                memmove(resp, resp + safe_len, MARKER_LEN - 1);
                len = MARKER_LEN - 1;
            }
        }
    }

    close(sock);
    return 0;
}
