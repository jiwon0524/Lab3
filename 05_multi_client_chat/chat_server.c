#include "chat_common.h"
#include <pthread.h>
#include <sys/time.h>

typedef struct {
    int fd;
    int registered;
    char name[NAME_SIZE];
} Client;

Client clients[MAX_CLIENTS];

pthread_mutex_t clients_mutex =
    PTHREAD_MUTEX_INITIALIZER;

void broadcast(const char *message)
{
    pthread_mutex_lock(&clients_mutex);

    printf("%s", message);
    fflush(stdout);

    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].fd >= 0 &&
            clients[i].registered) {

            if (send_all(clients[i].fd, message) < 0)
                shutdown(clients[i].fd, SHUT_RDWR);
        }
    }

    pthread_mutex_unlock(&clients_mutex);
}

void *handle_client(void *arg)
{
    int index = *(int *)arg;
    free(arg);

    int fd = clients[index].fd;

    char name[NAME_SIZE];
    char buffer[BUFFER_SIZE];
    char message[BUFFER_SIZE + NAME_SIZE + 64];

    if (recv_line(fd, name, sizeof(name)) <= 0)
        goto cleanup;

    pthread_mutex_lock(&clients_mutex);

    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].registered &&
            strcmp(clients[i].name, name) == 0) {

            send_all(fd, "[SYSTEM] Name already in use.\n");
            pthread_mutex_unlock(&clients_mutex);
            goto cleanup;
        }
    }

    snprintf(clients[index].name,
             NAME_SIZE, "%s", name);

    clients[index].registered = 1;

    pthread_mutex_unlock(&clients_mutex);

    snprintf(message, sizeof(message),
             "[SYSTEM] %s joined the chat.\n", name);

    broadcast(message);

    while (1) {
        int received = recv_line(fd, buffer,
                                 sizeof(buffer));

        if (received < 0)
            break;

        if (strcmp(buffer, "/quit") == 0)
            break;

        if (received == 0)
            continue;

        snprintf(message, sizeof(message),
                 "[%s] %s\n", name, buffer);

        broadcast(message);
    }

cleanup:
    pthread_mutex_lock(&clients_mutex);

    int was_registered = clients[index].registered;

    clients[index].registered = 0;
    clients[index].name[0] = '\0';

    close(fd);
    clients[index].fd = -1;

    pthread_mutex_unlock(&clients_mutex);

    if (was_registered) {
        snprintf(message, sizeof(message),
                 "[SYSTEM] %s left the chat.\n", name);

        broadcast(message);
    }

    return NULL;
}

int main(void)
{
    int server_fd;
    struct sockaddr_in address = {0};

    for (int i = 0; i < MAX_CLIENTS; i++)
        clients[i].fd = -1;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    int opt = 1;

    setsockopt(server_fd, SOL_SOCKET,
               SO_REUSEADDR, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address,
             sizeof(address)) < 0) {
        perror("bind");
        close(server_fd);
        return EXIT_FAILURE;
    }

    if (listen(server_fd, MAX_CLIENTS) < 0) {
        perror("listen");
        close(server_fd);
        return EXIT_FAILURE;
    }

    printf("===== Multi-Client Chat Server =====\n");
    printf("Server IP   : 127.0.0.1\n");
    printf("Server Port : %d\n", PORT);
    printf("Max Clients : %d\n", MAX_CLIENTS);
    printf("Status      : Waiting for clients...\n\n");

    while (1) {
        int client_fd = accept(server_fd, NULL, NULL);

        if (client_fd < 0) {
            if (errno == EINTR)
                continue;

            perror("accept");
            break;
        }

        struct timeval timeout = {
            .tv_sec = 2,
            .tv_usec = 0
        };

        setsockopt(client_fd, SOL_SOCKET,
                   SO_SNDTIMEO, &timeout, sizeof(timeout));

        pthread_mutex_lock(&clients_mutex);

        int index = -1;

        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (clients[i].fd == -1) {
                index = i;
                clients[i].fd = client_fd;
                clients[i].registered = 0;
                break;
            }
        }

        pthread_mutex_unlock(&clients_mutex);

        if (index == -1) {
            send_all(client_fd, "[SYSTEM] Server is full.\n");
            close(client_fd);
            continue;
        }

        int *arg = malloc(sizeof(int));

        if (arg == NULL) {
            pthread_mutex_lock(&clients_mutex);
            close(client_fd);
            clients[index].fd = -1;
            pthread_mutex_unlock(&clients_mutex);
            continue;
        }

        *arg = index;

        pthread_t thread;

        if (pthread_create(&thread, NULL,
                           handle_client, arg) != 0) {

            free(arg);

            pthread_mutex_lock(&clients_mutex);
            close(client_fd);
            clients[index].fd = -1;
            pthread_mutex_unlock(&clients_mutex);
            continue;
        }

        pthread_detach(thread);
    }

    close(server_fd);

    return EXIT_FAILURE;
}
