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
#define VECTORS_IMPLEMENTATION_
#include "vectors.h"

const size_t usleep_time = 100 * 1000;
const size_t max_request_len = 4096;
const size_t max_method_len = 8;
const size_t max_path_len = 512;
// hopefully you don't name your folders with these two names
const char *here_sp = "c3515iya25l035lo870ashgj721";
const char *parent_sp = "guhagjagugbnngvagahagaaaahg19aiowrt";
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
    if (strcmp(suffix, ".mp4") == 0) return "video/mp4";
    return "text/plain";
}

int main(int argc, char **argv)
{
    if (argc == 1) { fprintf(stderr, "error: please specify the port\nusage: serve [port]\n"); exit(67); }
    else if (argc > 2) { fprintf(stderr, "error: please only specify one port to serve at one time\nusage: serve [port]\n"); exit(67); }
    int port = atoi(argv[1]);
    if (port == 0) { fprintf(stderr, "error: invalid port number\n"); exit(67); }
    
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
    char here[max_path_len];
    sprintf(here, ".");
    while (1) {
        int client = accept(server, NULL, NULL);
        if (client < 0) { perror("accept"); continue; }
        char request[max_request_len], request_method[max_method_len], request_path[max_path_len];
        if (read(client, request, max_request_len) == -1) { perror("read"); close(client); continue; }
        if (sscanf(request, "%7s %255s", request_method, request_path) != 2) { printf("warning: failed to parse the request, closing the connection"); close(client); continue; }
        printf("request from client: %s %s\n", request_method, request_path);
        if (strstr(request_path, "/..") != NULL) { write(client, response404, strlen(response404)); close(client); continue; }
        char *qm = strrchr(request_path, '?');
        if (qm != NULL) *qm = '\0';

        char response_path[max_path_len];
        FILE *fp;
        bool skip_index_check = strcmp(here_sp, request_path + 1) == 0 || strcmp(parent_sp, request_path + 1) == 0;
        if (!skip_index_check) {
            size_t response_path_len = sprintf(response_path, "%s%s%s", here, request_path, "/index.html");
            response_path[response_path_len] = '\0';
            fp = fopen(response_path, "rb");
            if (!fp) {
                if (errno != ENOENT && errno != ENOTDIR) {
                    perror("fopen");
                    close(client);
                    continue;
                }
                response_path_len = sprintf(response_path, "%s%s", here, strcmp(request_path, "/") == 0 ? "" : request_path);
                response_path[response_path_len] = '\0';
            }
            fp = fopen(response_path, "rb");
            if (!fp) {
                if (errno == ENOENT) printf("warning: %s does not exist, skipping\n", response_path);
                else perror("fopen");
                close(client);
                continue;
            }
        } else {
            if (strcmp(here_sp, request_path + 1) == 0) {
                sprintf(response_path, "%s", here);
            } else {
                char *parent_pos = strrchr(here, '/');
                if (parent_pos != NULL) *parent_pos = '\0';
                sprintf(response_path, "%s", here);
            }
        }

        struct stat statbuf;
        if (stat(response_path, &statbuf) == -1) { perror("stat"); if (!skip_index_check) fclose(fp); close(client); continue; }
        if (!S_ISREG(statbuf.st_mode)) {
            DIR *dir = opendir(response_path);
            if (!dir) { perror("opendir"); close(client); continue; }
            char **ls = NULL;
            size_t content_size = 0;
            errno = 0;
            struct dirent *entry = readdir(dir);
            while (entry != NULL && errno == 0) {
                content_size += 32 + 2 * strlen(entry->d_name);
                vec_push(ls, strdup(entry->d_name));
                entry = readdir(dir);
            }
            if (errno != 0) { perror("readdir"); close(client); vec_liberate(ls); closedir(dir); continue; }
            char *content = malloc(content_size + 1);
            if (!content) { perror("malloc"); close(client); vec_liberate(ls); closedir(dir); continue; }
            size_t content_len = 0;
            size_t ls_len = vec_len(ls);
            for (size_t i = 0; i < ls_len; ++i) {
                const char *link;
                if (strcmp(ls[i], ".") == 0) link = here_sp;
                else if (strcmp(ls[i], "..") == 0) link = parent_sp;
                else link = ls[i];
                content_len += sprintf(content + content_len,
                                       "<a href=\"%s\">%s<br></a>\r\n",
                                       link, ls[i]);
            }
            content[content_len] = '\0';
            char header[256];
            int header_len = sprintf(header,
                                     "HTTP/1.0 200 OK\r\n"
                                     "Content-Type: text/html; charset=utf-8\r\n"
                                     "Cache-Control: no-store"
                                     "Content-Length: %zu\r\n"
                                     "\r\n",
                                     content_len);
            if (write(client, header, header_len) == -1) { perror("write"); close(client); vec_liberate(ls); free(content); closedir(dir); continue; }
            if (write(client, content, content_len) == -1) { perror("write"); close(client); vec_liberate(ls); free(content); closedir(dir); continue; }
            sprintf(here, "%s", response_path);
            printf("the directory here is: %s\n", here);
            vec_liberate(ls);
            if (!skip_index_check) fclose(fp);
            close(client);
            free(content);
            usleep(usleep_time);
            continue;
        }

        // if skip_index_check is true, below is not reached, and fp is guaranteed to be initialized
        char *content = malloc(statbuf.st_size + 1);
        if (!content) { perror("malloc"); fclose(fp); close(client); continue; }
        size_t content_size= fread(content, sizeof(char), statbuf.st_size / sizeof(char), fp);
        fclose(fp);
        if (content_size == 0) { printf("warning: failed to read %s, or it is an empty file, closing the connection\n", response_path); close(client); free(content);continue; }
        content[content_size] = '\0';
        char *suffix = strrchr(response_path, '.');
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
        usleep(usleep_time);
        continue;
    }
    return 0;
}
