.RECIPEPREFIX := >
CC = gcc
CFLAGS = -Wall -Wextra -O2 -pthread
GTK_FLAGS = $(shell pkg-config --cflags --libs gtk+-3.0)

all: messenger_server messenger_client

messenger_server: messenger_server.c messenger_common.h chat_common.h
>$(CC) $(CFLAGS) messenger_server.c -o messenger_server

messenger_client: messenger_client.c messenger_common.h chat_common.h
>$(CC) $(CFLAGS) messenger_client.c -o messenger_client $(GTK_FLAGS)

clean:
>rm -f messenger_server messenger_client

.PHONY: all clean
