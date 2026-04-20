#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#define CLOSESOCKET closesocket
#else
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#define CLOSESOCKET close
#endif

#define PORT 8080
#define BUFFER_SIZE 8192

void get_timestamp(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", tm_info);
}

void log_request(const char *method, const char *path, int status_code, const char *status_text) {
    char timestamp[64];
    get_timestamp(timestamp, sizeof(timestamp));
    printf("[%s] %s %s -> %d %s\n", timestamp, method, path, status_code, status_text);
}

void send_text_response(int client_fd, int status_code, const char *status_text, const char *content_type, const char *body) {
    char header[BUFFER_SIZE];
    int body_length = (int)strlen(body);

    int header_length = sprintf(header,
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n\r\n",
        status_code, status_text, content_type, body_length);

    send(client_fd, header, header_length, 0);
    send(client_fd, body, body_length, 0);
}

void send_file_with_status(int client_fd, const char *filename, const char *content_type,
                           int status_code, const char *status_text,
                           const char *method, const char *path) {
    FILE *file = fopen(filename, "rb");

    if (file == NULL) {
        const char *fallback = "<h1>500 Internal Server Error</h1><p>Could not open response file.</p>";
        send_text_response(client_fd, 500, "Internal Server Error", "text/html", fallback);
        log_request(method, path, 500, "Internal Server Error");
        return;
    }

    char body[BUFFER_SIZE];
    int file_size = fread(body, 1, BUFFER_SIZE - 1, file);
    fclose(file);

    char header[BUFFER_SIZE];
    int header_length = sprintf(header,
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n\r\n",
        status_code, status_text, content_type, file_size);

    send(client_fd, header, header_length, 0);
    send(client_fd, body, file_size, 0);

    log_request(method, path, status_code, status_text);
}

int main() {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("WSAStartup failed\n");
        return 1;
    }
#endif

    int server_fd, client_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    char buffer[BUFFER_SIZE];

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket failed");
        return 1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        CLOSESOCKET(server_fd);
        return 1;
    }

    if (listen(server_fd, 10) < 0) {
        perror("listen failed");
        CLOSESOCKET(server_fd);
        return 1;
    }

    printf("Professional Micro HTTP Server running on port %d...\n", PORT);

    while (1) {
        client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_fd < 0) {
            perror("accept failed");
            continue;
        }

        memset(buffer, 0, BUFFER_SIZE);
        int bytes_received = recv(client_fd, buffer, BUFFER_SIZE - 1, 0);

        if (bytes_received <= 0) {
            CLOSESOCKET(client_fd);
            continue;
        }

        printf("\n----- Raw Request -----\n%s\n-----------------------\n", buffer);

        char method[16] = {0};
        char path[256] = {0};
        char version[32] = {0};

        int parsed = sscanf(buffer, "%15s %255s %31s", method, path, version);

        if (parsed != 3) {
            const char *body = "<h1>400 Bad Request</h1><p>Invalid HTTP request format.</p>";
            send_text_response(client_fd, 400, "Bad Request", "text/html", body);
            log_request("UNKNOWN", "UNKNOWN", 400, "Bad Request");
            CLOSESOCKET(client_fd);
            continue;
        }

        if (strcmp(method, "GET") != 0) {
            const char *body = "<h1>405 Method Not Allowed</h1><p>Only GET is supported.</p>";
            send_text_response(client_fd, 405, "Method Not Allowed", "text/html", body);
            log_request(method, path, 405, "Method Not Allowed");
            CLOSESOCKET(client_fd);
            continue;
        }

        if (strstr(path, "..") != NULL) {
            const char *body = "<h1>400 Bad Request</h1><p>Invalid path detected.</p>";
            send_text_response(client_fd, 400, "Bad Request", "text/html", body);
            log_request(method, path, 400, "Bad Request");
            CLOSESOCKET(client_fd);
            continue;
        }

        if (strcmp(path, "/") == 0) {
            send_file_with_status(client_fd, "www/index.html", "text/html", 200, "OK", method, path);
        }
        else if (strcmp(path, "/about") == 0) {
            send_file_with_status(client_fd, "www/about.html", "text/html", 200, "OK", method, path);
        }
        else if (strcmp(path, "/contact") == 0) {
            send_file_with_status(client_fd, "www/contact.html", "text/html", 200, "OK", method, path);
        }
        else if (strcmp(path, "/style.css") == 0) {
            send_file_with_status(client_fd, "www/style.css", "text/css", 200, "OK", method, path);
        }
        else {
            send_file_with_status(client_fd, "www/404.html", "text/html", 404, "Not Found", method, path);
        }

        CLOSESOCKET(client_fd);
    }

    CLOSESOCKET(server_fd);

#ifdef _WIN32
    WSACleanup();
#endif

    return 0;
}