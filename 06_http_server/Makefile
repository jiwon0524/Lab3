CC = gcc
CFLAGS = -Wall -Wextra -O2

all: http_server cgi-bin/hello

http_server: http_server.c
	$(CC) $(CFLAGS) http_server.c -o http_server

cgi-bin/hello: cgi-bin/hello.c
	$(CC) $(CFLAGS) cgi-bin/hello.c -o cgi-bin/hello

clean:
	rm -f http_server cgi-bin/hello

.PHONY: all clean
