/*
 * server.c - RemoteShell TCP Server
 *
 * Accepts one TCP client at a time, receives shell commands, executes them
 * with popen(), and sends the output back to the client.
 */

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define BUF_SIZE 1024
#define END_MARKER "<<END>>\n"

/* Send all bytes in buf over sockfd, handling partial sends. */
static int send_all(int sockfd, const char *buf, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = send(sockfd, buf + sent, len - sent, 0);
        if (n <= 0) {
            return -1;
        }
        sent += (size_t)n;
    }
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        return 1;
    }

    int port = atoi(argv[1]);
    if (port <= 0 || port > 65535) {
        fprintf(stderr, "Invalid port number: %s\n", argv[1]);
        return 1;
    }

    /* 1. Create TCP socket */
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return 1;
    }

    /* 2. Allow quick port reuse after server restart */
    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        close(server_fd);
        return 1;
    }

    /* 3. Bind to all local interfaces on the given port */
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons((uint16_t)port);

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    /* 4. Start listening with backlog 5 */
    if (listen(server_fd, 5) < 0) {
        perror("listen");
        close(server_fd);
        return 1;
    }

    printf("SERVER waiting for CLIENT on port %d...\n", port);

    /* 5. Main accept loop: handle one client at a time */
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_fd < 0) {
            perror("accept");
            continue;
        }

        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, sizeof(client_ip));
        printf("Client connected: %s\n", client_ip);

        /* 6. Command loop for the connected client */
        char cmd[BUF_SIZE];
        while (1) {
            ssize_t n = recv(client_fd, cmd, sizeof(cmd) - 1, 0);
            if (n <= 0) {
                if (n < 0) perror("recv");
                break;
            }
            cmd[n] = '\0';

            /* Strip trailing newline/carriage return */
            cmd[strcspn(cmd, "\r\n")] = '\0';

            printf("[client %s] %s\n", client_ip, cmd);

            if (strcmp(cmd, "exit") == 0) {
                break;
            }

            /* Execute command and stream output back to client */
            FILE *fp = popen(cmd, "r");
            if (fp == NULL) {
                perror("popen");
                const char *err_msg = "[error running command]\n";
                send_all(client_fd, err_msg, strlen(err_msg));
                send_all(client_fd, END_MARKER, strlen(END_MARKER));
                continue;
            }

            char out[BUF_SIZE];
            size_t total_read = 0;
            size_t bytes;
            while ((bytes = fread(out, 1, sizeof(out), fp)) > 0) {
                if (send_all(client_fd, out, bytes) < 0) {
                    perror("send");
                    break;
                }
                total_read += bytes;
            }
            pclose(fp);

            if (total_read == 0) {
                const char *no_out = "[no output]";
                send_all(client_fd, no_out, strlen(no_out));
            }
            send_all(client_fd, END_MARKER, strlen(END_MARKER));
        }

        close(client_fd);
        printf("Client disconnected: %s\n", client_ip);
    }

    close(server_fd);
    return 0;
}
