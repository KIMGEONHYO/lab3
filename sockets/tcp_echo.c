#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

enum { PORT = 5050 };

static void fail(const char *operation)
{
    perror(operation);
    exit(EXIT_FAILURE);
}

static char receive_byte(int fd)
{
    char byte;
    ssize_t received = recv(fd, &byte, 1, 0);

    if (received < 0) {
        fail("recv");
    }
    if (received == 0) {
        fputs("Peer closed the connection before sending a byte.\n", stderr);
        exit(EXIT_FAILURE);
    }
    return byte;
}

static void run_server(int listener, const struct sockaddr_in *address)
{
    if (bind(listener, (const struct sockaddr *)address, sizeof(*address)) < 0) {
        fail("bind");
    }
    if (listen(listener, 1) < 0) {
        fail("listen");
    }

    printf("[Server] Waiting on 127.0.0.1:%d\n", PORT);
    fflush(stdout);

    int client = accept(listener, NULL, NULL);
    if (client < 0) {
        fail("accept");
    }

    char byte = receive_byte(client);
    printf("[Server] Received: %c\n", byte);

    if (send(client, &byte, 1, MSG_NOSIGNAL) != 1) {
        fail("send");
    }
    printf("[Server] Echoed: %c\n", byte);
    close(client);
}

static void run_client(int fd, const struct sockaddr_in *address)
{
    if (connect(fd, (const struct sockaddr *)address, sizeof(*address)) < 0) {
        fail("connect");
    }

    char byte = 'A';
    if (send(fd, &byte, 1, MSG_NOSIGNAL) != 1) {
        fail("send");
    }
    printf("[Client] Sent: %c\n", byte);

    char reply = receive_byte(fd);
    printf("[Client] Received: %c\n", reply);
}

int main(int argc, char *argv[])
{
    if (argc != 2 ||
        (strcmp(argv[1], "server") != 0 && strcmp(argv[1], "client") != 0)) {
        fprintf(stderr, "Usage: %s server|client\n", argv[0]);
        return EXIT_FAILURE;
    }

    struct sockaddr_in address = {
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr.s_addr = htonl(INADDR_LOOPBACK)
    };

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        fail("socket");
    }

    if (strcmp(argv[1], "server") == 0) {
        run_server(fd, &address);
    } else {
        run_client(fd, &address);
    }

    close(fd);
    return EXIT_SUCCESS;
}
