#ifndef CHAT_COMMON_H
#define CHAT_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9000
#define BUFFER_SIZE 1024
#define MAX_CLIENTS 10
#define NAME_SIZE 32

static inline int send_all(int fd, const char *data)
{
    size_t length = strlen(data);
    size_t total = 0;

    while (total < length) {
        ssize_t n = send(fd, data + total,
                         length - total, MSG_NOSIGNAL);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return -1;

        total += (size_t)n;
    }

    return 0;
}

static inline int recv_line(int fd, char *buffer, size_t size)
{
    size_t pos = 0;
    char ch;

    while (1) {
        ssize_t n = recv(fd, &ch, 1, 0);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return -1;

        if (ch == '\n') {
            buffer[pos] = '\0';
            return (int)pos;
        }

        if (ch == '\r')
            continue;

        if (pos >= size - 1 || ch == '\0')
            return -1;

        buffer[pos++] = ch;
    }
}

#endif
