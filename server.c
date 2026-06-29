#include <netdb.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdio.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>

#define MAX_BUF 4096

struct http_request {
    char method[16];
    char path[256];
    char version[16];
    char *headers[32];
    int header_count;
    char *body;
};

const char* get_status_message(int code);
void build_http_response(int code, char *content_type, long content_length, char *response_buffer);
struct http_request parse_request(char* buffer);

int main(int argc, char* argv[]) {
    struct addrinfo hints, *res;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    int s = getaddrinfo(NULL, "8080", &hints, &res);
    if (s != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(s));
        exit(EXIT_FAILURE);
    }

    int sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (sockfd == -1) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    int yes = 1;
    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int)) == -1) {
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }

    if (bind(sockfd, res->ai_addr, res->ai_addrlen) == -1) {
        perror("bind");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    if (listen(sockfd, 100) == -1) {
        perror("listen");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port 8080...\n");

    struct sockaddr_storage their_addr;
    socklen_t sin_size = sizeof(their_addr);

    while (1) {
        int new_fd = accept(sockfd, (struct sockaddr*)&their_addr, &sin_size);
        if (new_fd == -1) {
            perror("accept");
            continue;
        }

        char buffer[MAX_BUF] = {0};
        int total_received = 0;

        while (1) {
            int bytes = recv(new_fd, buffer + total_received, MAX_BUF - 1 - total_received, 0);
            if (bytes <= 0) {
                if (bytes == -1) perror("recv");
                break;
            }
            
            total_received += bytes;
            buffer[total_received] = '\0';

            if (strstr(buffer, "\r\n\r\n") || strstr(buffer, "\n\n")) {
                break;
            }
            if (total_received >= MAX_BUF - 1) {
                break;
            }
        }

        if (total_received == 0) {
            close(new_fd);
            continue;
        }

        struct http_request req = parse_request(buffer);
        
        char *file_path = req.path;
        if (file_path[0] == '/') file_path++; 
        if (strlen(file_path) == 0) file_path = "index.html"; 
        
        int code = 200;
        int html_req_fd = open(file_path, O_RDONLY);
        if (html_req_fd == -1) {
            perror("open");
            code = 404;
        }

        long content_length = 0;
        if (code == 200) {
            struct stat sb;
            if (fstat(html_req_fd, &sb) == -1) {
                perror("fstat");
                code = 500;
            } else {
                content_length = sb.st_size;
            }
        }

        char response_buffer[MAX_BUF];
        build_http_response(code, "text/html", content_length, response_buffer);
        
        if (send(new_fd, response_buffer, strlen(response_buffer), 0) == -1) {
            perror("send headers");
        }

        if (code == 200) {
            char file_buff[4096]; 
            ssize_t bytes_read;
            while ((bytes_read = read(html_req_fd, file_buff, sizeof(file_buff))) > 0) {
                if (send(new_fd, file_buff, bytes_read, 0) == -1) {
                    perror("send body");
                    break;
                }
            }
            if (bytes_read == -1) {
                perror("read");
            }
            close(html_req_fd);
        }
        close(new_fd); 
    }
}

struct http_request parse_request(char *buffer) {
    struct http_request req = {0}; 
    
    char *end_of_headers = strstr(buffer, "\r\n\r\n");
    if (end_of_headers != NULL) {
        *end_of_headers = '\0';
        req.body = end_of_headers + 4;
    } else {
        end_of_headers = strstr(buffer, "\n\n");
        if (end_of_headers != NULL) {
            *end_of_headers = '\0';
            req.body = end_of_headers + 2;
        }
    }

    char *line = strtok(buffer, "\r\n"); 
    if (line != NULL) {
        sscanf(line, " %15s %255s %15s", req.method, req.path, req.version);
    }

    while ((line = strtok(NULL, "\r\n")) != NULL) {
        if (req.header_count < 32) {
            req.headers[req.header_count] = line;
            req.header_count++;
        } else {
            break;
        }
    }

    return req;
}

const char* get_status_message(int code) {
    if (code == 200) return "OK";
    if (code == 404) return "Not Found";
    if (code == 500) return "Internal Server Error";
    return "Unknown";
}

void build_http_response(int code, char *content_type, long content_length, char *response_buffer) {
    sprintf(response_buffer, 
            "HTTP/1.1 %d %s\r\n"
            "Content-Type: %s\r\n"
            "Content-Length: %ld\r\n"
            "Connection: close\r\n"
            "\r\n", 
            code, get_status_message(code), content_type, content_length);
}
