#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

enum { PORT = 5051, MAX_CLIENTS = 8, MAX_LINE = 512 };

struct client {
    int fd;
    size_t used;
    char line[MAX_LINE];
};

static void disconnect_client(struct client *client)
{
    printf("[Server] Client fd=%d disconnected\n", client->fd);
    close(client->fd);
    client->fd = -1;
    client->used = 0;
}

static void broadcast(struct client clients[], const char *message, size_t length)
{
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].fd < 0) {
            continue;
        }
        ssize_t sent = send(clients[i].fd, message, length,
                            MSG_NOSIGNAL | MSG_DONTWAIT);
        if (sent != (ssize_t)length) {
            disconnect_client(&clients[i]);
        }
    }
}

static void receive_messages(struct client clients[], int index)
{
    struct client *sender = &clients[index];
    char bytes[256];
    ssize_t count = recv(sender->fd, bytes, sizeof(bytes), 0);

    if (count < 0 && errno == EINTR) {
        return;
    }
    if (count <= 0) {
        disconnect_client(sender);
        return;
    }

    for (ssize_t i = 0; i < count; i++) {
        sender->line[sender->used++] = bytes[i];

        if (bytes[i] == '\n') {
            char message[MAX_LINE + 32];
            int length = snprintf(message, sizeof(message), "[Client %d] %.*s",
                                  index + 1, (int)sender->used, sender->line);
            sender->used = 0;
            fputs(message, stdout);
            broadcast(clients, message, (size_t)length);
            if (sender->fd < 0) {
                return;
            }
        } else if (sender->used == sizeof(sender->line)) {
            disconnect_client(sender);
            return;
        }
    }
}

static void accept_client(int listener, struct client clients[])
{
    int fd = accept(listener, NULL, NULL);
    if (fd < 0) {
        perror("accept");
        return;
    }

    if (fd < FD_SETSIZE) {
        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (clients[i].fd < 0) {
                clients[i].fd = fd;
                clients[i].used = 0;
                printf("[Server] Client %d connected (fd=%d)\n", i + 1, fd);
                return;
            }
        }
    }
    close(fd);
}

int main(void)
{
    struct client clients[MAX_CLIENTS];
    for (int i = 0; i < MAX_CLIENTS; i++) {
        clients[i].fd = -1;
    }

    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }
    if (listener >= FD_SETSIZE) {
        fputs("Listening socket exceeds the select() descriptor limit.\n", stderr);
        close(listener);
        return EXIT_FAILURE;
    }

    int reuse = 1;
    if (setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        perror("setsockopt");
        close(listener);
        return EXIT_FAILURE;
    }

    struct sockaddr_in address = {
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr.s_addr = htonl(INADDR_LOOPBACK)
    };

    if (bind(listener, (const struct sockaddr *)&address, sizeof(address)) < 0 ||
        listen(listener, MAX_CLIENTS) < 0) {
        perror("bind/listen");
        close(listener);
        return EXIT_FAILURE;
    }

    printf("[Server] Listening on 127.0.0.1:%d\n", PORT);

    for (;;) {
        fd_set readable;
        FD_ZERO(&readable);
        FD_SET(listener, &readable);
        int max_fd = listener;

        for (int i = 0; i < MAX_CLIENTS; i++) {
            int fd = clients[i].fd;
            if (fd >= 0) {
                FD_SET(fd, &readable);
                if (fd > max_fd) {
                    max_fd = fd;
                }
            }
        }

        if (select(max_fd + 1, &readable, NULL, NULL, NULL) < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("select");
            break;
        }

        for (int i = 0; i < MAX_CLIENTS; i++) {
            int fd = clients[i].fd;
            if (fd >= 0 && FD_ISSET(fd, &readable)) {
                receive_messages(clients, i);
            }
        }
        if (FD_ISSET(listener, &readable)) {
            accept_client(listener, clients);
        }
    }

    close(listener);
    return EXIT_FAILURE;
}
