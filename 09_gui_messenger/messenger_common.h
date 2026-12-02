#ifndef MESSENGER_COMMON_H
#define MESSENGER_COMMON_H

#include "chat_common.h"

#define MESSENGER_PORT 9100
#define USER_LIMIT 20
#define FILE_LIMIT (10 * 1024 * 1024)

static inline int send_bytes(int fd, const void *data, size_t size)
{
    const char *p = data;

    while (size > 0) {
        ssize_t n = send(fd, p, size, MSG_NOSIGNAL);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return -1;

        p += n;
        size -= (size_t)n;
    }

    return 0;
}

static inline int recv_bytes(int fd, void *data, size_t size)
{
    char *p = data;

    while (size > 0) {
        ssize_t n = recv(fd, p, size, 0);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return -1;

        p += n;
        size -= (size_t)n;
    }

    return 0;
}

#endif
