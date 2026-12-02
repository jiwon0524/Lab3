#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_DATA 4096

int hex_value(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';

    c = tolower((unsigned char)c);

    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;

    return -1;
}

void url_decode(char *dest, const char *src)
{
    while (*src) {
        if (*src == '+') {
            *dest++ = ' ';
            src++;
        } else if (*src == '%' && src[1] && src[2] &&
                   hex_value(src[1]) >= 0 &&
                   hex_value(src[2]) >= 0) {
            int value = hex_value(src[1]) * 16
                        + hex_value(src[2]);

            *dest++ = value == 0 ? '?' : (char)value;
            src += 3;
        } else {
            *dest++ = *src++;
        }
    }

    *dest = '\0';
}

void print_html_safe(const char *text)
{
    while (*text) {
        switch (*text) {
            case '<': printf("&lt;"); break;
            case '>': printf("&gt;"); break;
            case '&': printf("&amp;"); break;
            case '"': printf("&quot;"); break;
            case '\'': printf("&#39;"); break;
            default: putchar(*text);
        }

        text++;
    }
}

int main(void)
{
    char data[MAX_DATA + 1] = {0};
    char name[MAX_DATA + 1] = "Guest";

    const char *method = getenv("REQUEST_METHOD");

    if (!method)
        method = "UNKNOWN";

    if (strcmp(method, "GET") == 0) {
        const char *query = getenv("QUERY_STRING");

        if (query)
            snprintf(data, sizeof(data), "%s", query);

    } else if (strcmp(method, "POST") == 0) {
        const char *length = getenv("CONTENT_LENGTH");
        long size = length ? strtol(length, NULL, 10) : 0;

        if (size < 0 || size > MAX_DATA)
            return EXIT_FAILURE;

        size_t n = fread(data, 1, (size_t)size, stdin);

        if (n != (size_t)size)
            return EXIT_FAILURE;

        data[n] = '\0';
    }

    char *value = strtok(data, "&");

    while (value) {
        if (strncmp(value, "name=", 5) == 0) {
            url_decode(name, value + 5);
            break;
        }

        value = strtok(NULL, "&");
    }

    printf("Content-Type: text/html; charset=UTF-8\r\n\r\n");

    printf("<!DOCTYPE html>");
    printf("<html><head><meta charset='UTF-8'>");
    printf("<title>CGI Test Result</title>");
    printf("<style>");
    printf("body{font-family:Arial;background:#f1f5f9;");
    printf("max-width:700px;margin:80px auto;}");
    printf("main{background:white;padding:35px;");
    printf("border-radius:12px;}");
    printf("h1{color:#17365d;}");
    printf(".pass{color:green;font-weight:bold;}");
    printf("</style></head><body><main>");

    printf("<h1>CGI Execution Result</h1>");

    printf("<h2>Hello, ");
    print_html_safe(name);
    printf("!</h2>");

    printf("<p>Request Method: ");
    print_html_safe(method);
    printf("</p>");

    printf("<p>CGI Program: hello</p>");
    printf("<p class='pass'>Verification: PASS</p>");
    printf("<a href='/'>Return to Home</a>");

    printf("</main></body></html>");

    return EXIT_SUCCESS;
}
