#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/types.h>
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>

const size_t max_request_len = 4096;
const size_t max_method_len = 8;
const size_t max_path_len = 512;
const char *response404 = "HTTP/1.0 404 not found\r\nContent-Type: text/html\r\n\r\n<h1>this page is not for you</h1>\n";

char *content_type(const char *suffix)
{
    if (suffix == NULL) return "text/plain";
    if (strcmp(suffix, ".html") == 0) return "text/html";
    if (strcmp(suffix, ".css") == 0) return "text/css";
    if (strcmp(suffix, ".js") == 0) return "text/javascript";
    if (strcmp(suffix, ".png") == 0) return "image/png";
    if (strcmp(suffix, ".jpeg") == 0) return "image/jpeg";
    if (strcmp(suffix, ".svg") == 0) return "image/svg";
    if (strcmp(suffix, ".ico") == 0) return "image/vnd.microsoft.icon";
    return "text/plain";
}

int main(int argc, char **argv)
{
    if (argc == 1) { fprintf(stderr, "error: please specify the port\nusage: serve [port]\n"); exit(67); }
    else if (argc > 2) { fprintf(stderr, "error: please only specify one port to serve at one time\nusage: serve [port]\n"); exit(67); }
    int port = atoi(argv[1]);
    
    int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == -1) { perror("socket"); exit(91); }
    int allow_reuse = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &allow_reuse, sizeof(allow_reuse));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;
    if (bind(server, (const struct sockaddr*)&addr, sizeof(addr)) == -1) { perror("bind"); exit(78); }

    if (listen(server, 10) == -1) { perror("listen"); exit(78); }
    printf("listening on port %d...\n", port);
    while (1) {
        int client = accept(server, NULL, NULL);
        if (client < 0) { perror("accept"); continue; }
        char request[max_request_len], request_method[max_method_len], request_path[max_path_len];
        if (read(client, request, max_request_len) == -1) { perror("read"); close(client); continue; }
        if (sscanf(request, "%7s %255s", request_method, request_path) != 2) { printf("warning: failed to parse the request, closing the connection"); close(client); continue; }
        printf("request from client: %s %s\n", request_method, request_path);
        if (strstr(request_path, "/..") != NULL) { write(client, response404, strlen(response404)); close(client); continue; }

        char response_path[max_path_len];
        bool request_root = strcmp(request_path, "/") == 0;
        const size_t response_path_len = sprintf(response_path, ".%s", request_root ? "/index.html" : request_path);
        response_path[response_path_len] = '\0';
        char *qm = strrchr(response_path, '?');
        if (qm != NULL) *qm = '\0';
        FILE *fp = fopen(response_path, "rb");
        if (!fp && errno == ENOENT) {
            if (request_root) {
                printf("regular file index.html does not exist; TODO\n");   
            } else printf("warning: %s does not exist, skipping\n", response_path);
            close(client);
            continue;
        } else if (!fp) { perror("fopen"); close(client); continue; }
        struct stat statbuf;
        if (stat(response_path, &statbuf) == -1) { perror("stat"); fclose(fp); close(client); continue; }
        if (!S_ISREG(statbuf.st_mode)) {
            if (request_root) {
                printf("regular file index.html does not exist; TODO\n");
            } else printf("warning: %s exists but is not a regular file, skipping\n", response_path);
            fclose(fp);
            close(client);
            continue;
        }
        char *content = malloc(statbuf.st_size + 1);
        if (!content) { perror("malloc"); fclose(fp); close(client); continue; }
        size_t content_size= fread(content, sizeof(char), statbuf.st_size / sizeof(char), fp);
        fclose(fp);
        if (content_size == 0) { printf("warning: failed to read %s, or it is an empty file, closing the connection", response_path); close(client); free(content);continue; }
        content[content_size] = '\0';
        char *suffix = strrchr(response_path, '.');
        //printf("%s\n", content_type(suffix));
        char header[256];
        int header_len = sprintf(header,
                                 "HTTP/1.0 200 OK\r\n"
                                 "Content-Type: %s; charset=utf-8\r\n"
                                 "Content-Length: %zu\r\n"
                                 "\r\n",
                                 content_type(suffix), content_size);
        if (write(client, header, header_len) == -1) { perror("write"); close(client); free(content); continue; }
        if (write(client, content, content_size) == -1) { perror("write"); close(client); free(content); continue; }
        close(client);
        free(content);
        continue;
    }
    return 0;
}
