#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/wait.h>

#define PORT 8081
#define MAX_HEADER 8192
#define MAX_BODY 4096
#define MAX_RESPONSE 65536

int send_all(int fd, const char *data, size_t size)
{
    size_t sent = 0;

    while (sent < size) {
        ssize_t n = send(fd, data + sent,
                         size - sent, MSG_NOSIGNAL);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return -1;

        sent += (size_t)n;
    }

    return 0;
}

void send_response(int fd, int status,
                   const char *reason,
                   const char *type,
                   const char *body, size_t length)
{
    char header[1024];

    int n = snprintf(header, sizeof(header),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n"
        "%s"
        "\r\n",
        status, reason, type, length,
        status == 405 ? "Allow: GET, POST\r\n" : "");

    if (send_all(fd, header, (size_t)n) == 0)
        send_all(fd, body, length);

    printf("[RESPONSE] %d %s\n", status, reason);
}

void send_error(int fd, int status, const char *reason)
{
    char body[512];

    snprintf(body, sizeof(body),
             "<html><body><h1>%d %s</h1>"
             "<a href='/'>Return to Home</a>"
             "</body></html>", status, reason);

    send_response(fd, status, reason,
                  "text/html; charset=UTF-8",
                  body, strlen(body));
}

void serve_index(int fd)
{
    FILE *file = fopen("www/index.html", "rb");

    if (!file) {
        send_error(fd, 404, "Not Found");
        return;
    }

    char body[MAX_RESPONSE];

    size_t length = fread(body, 1, sizeof(body), file);

    if (ferror(file) || !feof(file)) {
        fclose(file);
        send_error(fd, 500, "Internal Server Error");
        return;
    }

    fclose(file);

    send_response(fd, 200, "OK",
                  "text/html; charset=UTF-8",
                  body, length);
}

void execute_cgi(int fd, const char *method,
                 const char *query,
                 const char *body, size_t length)
{
    FILE *input = tmpfile();
    FILE *output = tmpfile();

    if (!input || !output) {
        if (input) fclose(input);
        if (output) fclose(output);

        send_error(fd, 500, "Internal Server Error");
        return;
    }

    if (fwrite(body, 1, length, input) != length ||
        fflush(input) != 0 ||
        fseek(input, 0, SEEK_SET) != 0) {
        fclose(input);
        fclose(output);
        send_error(fd, 500, "Internal Server Error");
        return;
    }

    pid_t pid = fork();

    if (pid == 0) {
        char content_length[32];

        snprintf(content_length,
                 sizeof(content_length), "%zu", length);

        if (dup2(fileno(input), STDIN_FILENO) < 0 ||
            dup2(fileno(output), STDOUT_FILENO) < 0)
            _exit(126);

        fclose(input);
        fclose(output);
        close(fd);

        setenv("REQUEST_METHOD", method, 1);
        setenv("QUERY_STRING", query, 1);
        setenv("CONTENT_LENGTH", content_length, 1);
        setenv("CONTENT_TYPE",
               "application/x-www-form-urlencoded", 1);
        setenv("SCRIPT_NAME", "/cgi-bin/hello", 1);

        execl("./cgi-bin/hello", "hello", (char *)NULL);

        _exit(127);
    }

    fclose(input);

    if (pid < 0) {
        fclose(output);
        send_error(fd, 500, "Internal Server Error");
        return;
    }

    int status;
    pid_t result;

    do {
        result = waitpid(pid, &status, 0);
    } while (result < 0 && errno == EINTR);

    if (result < 0 ||
        !WIFEXITED(status) ||
        WEXITSTATUS(status) != 0) {

        fclose(output);
        send_error(fd, 500, "CGI Execution Failed");
        return;
    }

    printf("[CGI] Execution completed: PID %d\n", pid);

    rewind(output);

    char response[MAX_RESPONSE + 1];

    size_t n = fread(response, 1, MAX_RESPONSE, output);

    if (ferror(output) || !feof(output)) {
        fclose(output);
        send_error(fd, 500, "Internal Server Error");
        return;
    }

    fclose(output);

    response[n] = '\0';

    char *content = strstr(response, "\r\n\r\n");

    if (!content) {
        send_error(fd, 500, "Invalid CGI Response");
        return;
    }

    content += 4;

    send_response(fd, 200, "OK",
                  "text/html; charset=UTF-8",
                  content, n - (size_t)(content - response));
}

void handle_client(int fd)
{
    char header[MAX_HEADER + 1] = {0};
    size_t used = 0;

    while (used < MAX_HEADER) {
        ssize_t n = recv(fd, header + used, 1, 0);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return;

        used++;

        if (used >= 4 &&
            memcmp(header + used - 4,
                   "\r\n\r\n", 4) == 0)
            break;
    }

    if (used < 4 ||
        memcmp(header + used - 4, "\r\n\r\n", 4) != 0) {
        send_error(fd, 431, "Request Header Fields Too Large");
        return;
    }

    header[used] = '\0';

    char method[16], target[2048], version[16];

    if (sscanf(header, "%15s %2047s %15s",
               method, target, version) != 3 ||
        (strcmp(version, "HTTP/1.1") != 0 &&
         strcmp(version, "HTTP/1.0") != 0)) {

        send_error(fd, 400, "Bad Request");
        return;
    }

    printf("\n[REQUEST] %s %s %s\n",
           method, target, version);

    if (strcmp(method, "GET") != 0 &&
        strcmp(method, "POST") != 0) {

        send_error(fd, 405, "Method Not Allowed");
        return;
    }

    long content_length = 0;
    int has_length = 0;

    char *line = strstr(header, "\r\n");

    while (line) {
        line += 2;

        if (*line == '\r')
            break;

        char *end = strstr(line, "\r\n");

        if (!end)
            break;

        *end = '\0';

        if (strncasecmp(line, "Transfer-Encoding:", 18) == 0) {
            send_error(fd, 501, "Not Implemented");
            return;
        }

        if (strncasecmp(line, "Content-Length:", 15) == 0) {
            char *number = line + 15;
            char *tail;

            errno = 0;
            long value = strtol(number, &tail, 10);

            if (has_length || number == tail ||
                errno != 0 || *tail != '\0' || value < 0) {

                send_error(fd, 400, "Bad Request");
                return;
            }

            content_length = value;
            has_length = 1;
        }

        *end = '\r';
        line = end;
    }

    if (content_length > MAX_BODY) {
        send_error(fd, 413, "Payload Too Large");
        return;
    }

    if (strcmp(method, "POST") == 0 && !has_length) {
        send_error(fd, 411, "Length Required");
        return;
    }

    char body[MAX_BODY + 1] = {0};
    size_t received = 0;

    while (received < (size_t)content_length) {
        ssize_t n = recv(fd, body + received,
                         (size_t)content_length - received, 0);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0) {
            send_error(fd, 400, "Incomplete Request Body");
            return;
        }

        received += (size_t)n;
    }

    body[received] = '\0';

    char *query = strchr(target, '?');

    if (query)
        *query++ = '\0';
    else
        query = "";

    if (strcmp(target, "/cgi-bin/hello") == 0) {

        printf("[CGI] Request Method: %s\n", method);
        printf("[CGI] Query String  : %s\n", query);
        printf("[CGI] Content Length: %zu\n", received);

        execute_cgi(fd, method, query, body, received);

    } else if (strcmp(method, "GET") == 0 &&
               (strcmp(target, "/") == 0 ||
                strcmp(target, "/index.html") == 0)) {

        printf("[GET] Serving static HTML page\n");
        serve_index(fd);

    } else if (strcmp(target, "/") == 0 ||
               strcmp(target, "/index.html") == 0) {

        send_error(fd, 405, "Method Not Allowed");

    } else {
        send_error(fd, 404, "Not Found");
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    int opt = 1;

    setsockopt(server_fd, SOL_SOCKET,
               SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in address = {0};

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address,
             sizeof(address)) < 0) {

        perror("bind");
        close(server_fd);
        return EXIT_FAILURE;
    }

    if (listen(server_fd, 10) < 0) {
        perror("listen");
        close(server_fd);
        return EXIT_FAILURE;
    }

    printf("===== Lab3 HTTP Web Server =====\n");
    printf("Address : http://127.0.0.1:%d\n", PORT);
    printf("Methods : GET, POST\n");
    printf("CGI     : Enabled\n");
    printf("Status  : Running\n");

    while (1) {
        int fd = accept(server_fd, NULL, NULL);

        if (fd < 0) {
            if (errno == EINTR)
                continue;

            perror("accept");
            break;
        }

        struct timeval timeout = {
            .tv_sec = 5,
            .tv_usec = 0
        };

        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO,
                   &timeout, sizeof(timeout));

        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO,
                   &timeout, sizeof(timeout));

        handle_client(fd);

        close(fd);
    }

    close(server_fd);

    return EXIT_FAILURE;
}
