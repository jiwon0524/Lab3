#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define BUFFER_SIZE 1024

int main(void)
{
    int server_fd, client_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);

    char buffer[BUFFER_SIZE] = {0};
    const char *response = "Hello, Client!";

    printf("===== TCP Socket Server =====\n");

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    printf("[OK] Socket created\n");

    int opt = 1;

    setsockopt(server_fd, SOL_SOCKET,
               SO_REUSEADDR, &opt, sizeof(opt));

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    server_addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0) {
        perror("bind");
        close(server_fd);
        return EXIT_FAILURE;
    }

    printf("[OK] Address binding: 127.0.0.1:%d\n", PORT);

    if (listen(server_fd, 5) < 0) {
        perror("listen");
        close(server_fd);
        return EXIT_FAILURE;
    }

    printf("[OK] Listening for connections...\n");

    client_fd = accept(server_fd,
                       (struct sockaddr *)&client_addr,
                       &client_len);

    if (client_fd < 0) {
        perror("accept");
        close(server_fd);
        return EXIT_FAILURE;
    }

    printf("[OK] Client connected: %s:%d\n",
           inet_ntoa(client_addr.sin_addr),
           ntohs(client_addr.sin_port));

    ssize_t received = recv(client_fd, buffer,
                            sizeof(buffer) - 1,
                            MSG_WAITALL * 0);

    if (received <= 0) {
        fprintf(stderr, "Receive failed\n");
        close(client_fd);
        close(server_fd);
        return EXIT_FAILURE;
    }

    buffer[received] = '\0';

    printf("[RECV] %s\n", buffer);
    printf("[RECV] %zd bytes\n", received);

    ssize_t sent = send(client_fd, response,
                        strlen(response), MSG_NOSIGNAL);

    if (sent != (ssize_t)strlen(response)) {
        fprintf(stderr, "Send failed or incomplete\n");
        close(client_fd);
        close(server_fd);
        return EXIT_FAILURE;
    }

    printf("[SEND] %s\n", response);
    printf("[SEND] %zd bytes\n", sent);

    close(client_fd);
    close(server_fd);

    printf("[OK] Connection closed\n");

    printf("\n===== Test Result =====\n");
    printf("Verification: %s\n",
           strcmp(buffer, "Hello, Server!") == 0
           ? "PASS" : "FAIL");

    return strcmp(buffer, "Hello, Server!") == 0
           ? EXIT_SUCCESS : EXIT_FAILURE;
}
