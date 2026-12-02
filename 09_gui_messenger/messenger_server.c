#include "messenger_common.h"
#include <pthread.h>
#include <sys/time.h>
#include <ctype.h>

typedef struct {
    int fd;
    int active;
    char name[32];
    char room[32];
} User;

static User users[USER_LIMIT];

static pthread_mutex_t mutex =
    PTHREAD_MUTEX_INITIALIZER;

static int valid_name(const char *s)
{
    if (!*s)
        return 0;

    for (; *s; s++)
        if (!isalnum((unsigned char)*s) &&
            *s != '_' && *s != '-')
            return 0;

    return 1;
}

static void broadcast_room(const char *room,
                           const char *header,
                           const void *data,
                           size_t size,
                           int exclude)
{
    pthread_mutex_lock(&mutex);

    for (int i = 0; i < USER_LIMIT; i++) {
        if (users[i].fd >= 0 &&
            users[i].active &&
            users[i].fd != exclude &&
            strcmp(users[i].room, room) == 0) {

            if (send_all(users[i].fd, header) < 0 ||
                (size > 0 &&
                 send_bytes(users[i].fd, data, size) < 0)) {

                shutdown(users[i].fd, SHUT_RDWR);
            }
        }
    }

    pthread_mutex_unlock(&mutex);
}

static void *handle_user(void *arg)
{
    int index = *(int *)arg;
    free(arg);

    int fd = users[index].fd;

    char line[4096];
    char name[32] = {0};
    char room[32] = {0};
    char message[8192];

    int registered = 0;

    if (recv_line(fd, line, sizeof(line)) < 0)
        goto cleanup;

    if (sscanf(line, "JOIN %31s %31s", name, room) != 2 ||
        !valid_name(name) || !valid_name(room)) {

        send_all(fd, "TEXT [SYSTEM] Invalid registration\n");
        goto cleanup;
    }

    pthread_mutex_lock(&mutex);

    for (int i = 0; i < USER_LIMIT; i++) {
        if (users[i].active &&
            strcmp(users[i].name, name) == 0) {

            pthread_mutex_unlock(&mutex);

            send_all(fd, "TEXT [SYSTEM] Duplicate username\n");
            goto cleanup;
        }
    }

    strcpy(users[index].name, name);
    strcpy(users[index].room, room);

    if (send_all(fd, "TEXT [SYSTEM] Registration successful\n") < 0) {
        pthread_mutex_unlock(&mutex);
        goto cleanup;
    }

    users[index].active = 1;
    registered = 1;

    pthread_mutex_unlock(&mutex);

    printf("[JOIN] %s | Room: %s\n", name, room);

    snprintf(message, sizeof(message),
             "TEXT [SYSTEM] %s joined room %s\n",
             name, room);

    broadcast_room(room, message, NULL, 0, -1);

    while (recv_line(fd, line, sizeof(line)) >= 0) {

        if (strcmp(line, "/quit") == 0)
            break;

        if (strncmp(line, "MSG ", 4) == 0) {

            snprintf(message, sizeof(message),
                     "TEXT [%s] %s\n", name, line + 4);

            printf("[CHAT] Room: %s | %s: %s\n",
                   room, name, line + 4);

            broadcast_room(room, message, NULL, 0, -1);

        } else if (strncmp(line, "FILE ", 5) == 0) {

            size_t size;
            char filename[256];

            if (sscanf(line + 5, "%zu %255[^\n]",
                       &size, filename) != 2 ||
                size > FILE_LIMIT ||
                strchr(filename, '/') ||
                strchr(filename, '\\') ||
                strcmp(filename, ".") == 0 ||
                strcmp(filename, "..") == 0)
                break;

            unsigned char *data = malloc(size ? size : 1);

            if (!data)
                break;

            if (recv_bytes(fd, data, size) < 0) {
                free(data);
                break;
            }

            printf("[FILE] %s | Room: %s | %s | %zu bytes\n",
                   name, room, filename, size);

            snprintf(message, sizeof(message),
                     "FILE %zu %s %s\n",
                     size, name, filename);

            broadcast_room(room, message, data, size, fd);

            free(data);

            snprintf(message, sizeof(message),
                     "TEXT [SYSTEM] %s sent file: %s (%zu bytes)\n",
                     name, filename, size);

            broadcast_room(room, message, NULL, 0, -1);
        }
    }

cleanup:
    pthread_mutex_lock(&mutex);

    users[index].active = 0;

    close(fd);

    users[index].fd = -1;

    pthread_mutex_unlock(&mutex);

    if (registered) {
        printf("[LEAVE] %s | Room: %s\n", name, room);

        snprintf(message, sizeof(message),
                 "TEXT [SYSTEM] %s left the room\n", name);

        broadcast_room(room, message, NULL, 0, -1);
    }

    return NULL;
}

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);

    for (int i = 0; i < USER_LIMIT; i++)
        users[i].fd = -1;

    int server = socket(AF_INET, SOCK_STREAM, 0);

    if (server < 0) {
        perror("socket");
        return 1;
    }

    int opt = 1;

    setsockopt(server, SOL_SOCKET,
               SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {0};

    addr.sin_family = AF_INET;
    addr.sin_port = htons(MESSENGER_PORT);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (bind(server, (struct sockaddr *)&addr,
             sizeof(addr)) < 0 ||
        listen(server, USER_LIMIT) < 0) {

        perror("Server setup");
        close(server);
        return 1;
    }

    printf("===== Lab3 GUI Messenger Server =====\n");
    printf("Address     : 127.0.0.1:9100\n");
    printf("Max Users   : %d\n", USER_LIMIT);
    printf("Chat Rooms  : Enabled\n");
    printf("File Transfer: Enabled\n");
    printf("Status      : Running\n\n");

    while (1) {

        int fd = accept(server, NULL, NULL);

        if (fd < 0) {
            if (errno == EINTR)
                continue;

            perror("accept");
            break;
        }

        struct timeval timeout = {3, 0};

        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO,
                   &timeout, sizeof(timeout));

        pthread_mutex_lock(&mutex);

        int index = -1;

        for (int i = 0; i < USER_LIMIT; i++) {
            if (users[i].fd == -1) {
                index = i;
                users[i].fd = fd;
                users[i].active = 0;
                break;
            }
        }

        pthread_mutex_unlock(&mutex);

        if (index < 0) {
            send_all(fd, "TEXT [SYSTEM] Server is full\n");
            close(fd);
            continue;
        }

        int *arg = malloc(sizeof(int));

        if (!arg) {
            pthread_mutex_lock(&mutex);
            close(fd);
            users[index].fd = -1;
            pthread_mutex_unlock(&mutex);
            continue;
        }

        *arg = index;

        pthread_t thread;

        if (pthread_create(&thread, NULL,
                           handle_user, arg) == 0) {

            pthread_detach(thread);

        } else {
            free(arg);

            pthread_mutex_lock(&mutex);
            close(fd);
            users[index].fd = -1;
            pthread_mutex_unlock(&mutex);
        }
    }

    close(server);

    return 0;
}
