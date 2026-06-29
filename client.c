#include <stdlib.h>
#include <stdio.h>
#include <netdb.h>
#include <sys/socket.h>
#include <string.h>
#include <unistd.h>

void request_builder(const char* host, const char* path, char* buffer, size_t buffer_size);

int main (int argc, char *argv[]) {
    struct addrinfo hints, *res;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    getaddrinfo("127.0.0.1", "8080", &hints, &res);

    int sock_fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if(sock_fd == -1){
        perror("socket");
        exit(EXIT_FAILURE);
    }

    if (connect(sock_fd, res->ai_addr, res->ai_addrlen) == -1) {
        perror("connect");
        close(sock_fd);
        exit(1);
    }

    printf("connected to server! \n");

    char request[511];
    char host[] = "127.0.0.1";
    char path[63] = "/";

    if(argc > 1){
        strcpy(path, argv[1]);
    }

    request_builder(host, path, request, sizeof(request));

    send(sock_fd, request, strlen(request), 0);

    char buffer[4096];
    size_t bytes_received;
    while((bytes_received = recv(sock_fd, buffer, sizeof(buffer), 0)) > 0){
        buffer[bytes_received] = '\0';
        printf("%s", buffer);
    }

    close(sock_fd);
    
    return 0;
}

void request_builder(const char* host, const char* path, char* buffer, size_t buffer_size){
    snprintf(buffer, buffer_size, 
             "GET %s HTTP/1.1\r\n"
             "Host: %s\r\n"
             "Connection: close\r\n"
             "\r\n", path, host);
}
