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
    int sock;
    struct sockaddr_in server_addr;

    char buffer[BUFFER_SIZE] = {0};
    const char *message = "Hello, Server!";

    printf("===== TCP Socket Client =====\n");

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    printf("[OK] Socket created\n");

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, "127.0.0.1",
                  &server_addr.sin_addr) != 1) {
        fprintf(stderr, "Invalid address\n");
        close(sock);
        return EXIT_FAILURE;
    }

    if (connect(sock,
                (struct sockaddr *)&server_addr,
                sizeof(server_addr)) < 0) {
        perror("connect");
        close(sock);
        return EXIT_FAILURE;
    }

    printf("[OK] Connected to 127.0.0.1:%d\n", PORT);

    ssize_t sent = send(sock, message,
                        strlen(message), MSG_NOSIGNAL);

    if (sent != (ssize_t)strlen(message)) {
        fprintf(stderr, "Send failed or incomplete\n");
        close(sock);
        return EXIT_FAILURE;
    }

    printf("[SEND] %s\n", message);
    printf("[SEND] %zd bytes\n", sent);

    ssize_t received = recv(sock, buffer,
                            sizeof(buffer) - 1, 0);

    if (received <= 0) {
        fprintf(stderr, "Receive failed\n");
        close(sock);
        return EXIT_FAILURE;
    }

    buffer[received] = '\0';

    printf("[RECV] %s\n", buffer);
    printf("[RECV] %zd bytes\n", received);

    close(sock);

    printf("[OK] Connection closed\n");

    printf("\n===== Test Result =====\n");
    printf("Verification: %s\n",
           strcmp(buffer, "Hello, Client!") == 0
           ? "PASS" : "FAIL");

    return strcmp(buffer, "Hello, Client!") == 0
           ? EXIT_SUCCESS : EXIT_FAILURE;
}
