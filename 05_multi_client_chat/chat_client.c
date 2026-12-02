#include "chat_common.h"
#include <poll.h>

int main(int argc, char *argv[])
{
    if (argc != 2) {
        printf("Usage: %s <username>\n", argv[0]);
        return EXIT_FAILURE;
    }

    if (strlen(argv[1]) >= NAME_SIZE ||
        strlen(argv[1]) == 0 ||
        strchr(argv[1], '\n') ||
        strchr(argv[1], '\r')) {

        fprintf(stderr, "Invalid username\n");
        return EXIT_FAILURE;
    }

    int sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    struct sockaddr_in address = {0};

    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);

    inet_pton(AF_INET, "127.0.0.1",
              &address.sin_addr);

    if (connect(sock, (struct sockaddr *)&address,
                sizeof(address)) < 0) {

        perror("connect");
        close(sock);
        return EXIT_FAILURE;
    }

    printf("===== Multi-Client Chat Client =====\n");
    printf("Username : %s\n", argv[1]);
    printf("Server   : 127.0.0.1:%d\n", PORT);
    printf("Status   : Connected\n");
    printf("Exit     : /quit\n\n");

    char name[NAME_SIZE + 2];

    snprintf(name, sizeof(name), "%s\n", argv[1]);

    if (send_all(sock, name) < 0) {
        close(sock);
        return EXIT_FAILURE;
    }

    setvbuf(stdin, NULL, _IONBF, 0);

    struct pollfd fds[2] = {
        { .fd = STDIN_FILENO, .events = POLLIN },
        { .fd = sock, .events = POLLIN }
    };

    char buffer[BUFFER_SIZE];
    char message[BUFFER_SIZE + NAME_SIZE + 64];

    while (1) {
        int ready = poll(fds, 2, -1);

        if (ready < 0) {
            if (errno == EINTR)
                continue;
            break;
        }

        if (fds[1].revents & POLLIN) {
            if (recv_line(sock, message,
                          sizeof(message)) < 0)
                break;

            printf("%s\n", message);
            fflush(stdout);
        }

        if (fds[1].revents & (POLLERR | POLLHUP))
            break;

        if (fds[0].revents & POLLIN) {
            if (fgets(buffer, sizeof(buffer), stdin) == NULL)
                break;

            if (!strchr(buffer, '\n')) {
                int ch;

                while ((ch = getchar()) != '\n' &&
                       ch != EOF) {}

                printf("[SYSTEM] Message too long.\n");
                continue;
            }

            if (send_all(sock, buffer) < 0)
                break;

            if (strcmp(buffer, "/quit\n") == 0)
                break;
        }

        if (fds[0].revents & (POLLERR | POLLHUP))
            break;
    }

    close(sock);

    printf("\n[SYSTEM] Disconnected.\n");

    return EXIT_SUCCESS;
}
