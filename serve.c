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

const char *response404 =
    "HTTP/1.0 404 not found\r\n"
    "Content-Type: text/html\r\n"
    "\r\n"
    "<h1>this page is not for you</h1>\n";

int main(int argc, char **argv)
{
    if (argc == 1) {
        fprintf(stderr, "error: please specify the port\nusage: serve [port]\n");
        exit(67);
    } else if (argc > 2) {
        fprintf(stderr, "error: please only specify one port to serve at one time\nusage: serve [port]\n");
        exit(67);
    }
    int port = atoi(argv[1]);
    
    int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == -1) {
        perror("socket");
        exit(91);
    }
    int allow_reuse = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &allow_reuse, sizeof(allow_reuse));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;
    if (bind(server, (const struct sockaddr*)&addr, sizeof(addr)) == -1) {
        perror("bind");
        exit(78);
    }

    if (listen(server, 10) == -1) {
        perror("listen");
        exit(78);
    }
    printf("loading...\n");
    bool exist_index = false;
    DIR *dir = opendir(".");
    struct dirent *entry = readdir(dir);
    while (entry != NULL) {
        if (strcmp(entry->d_name, "index.html") == 0) exist_index = true;
        entry = readdir(dir);
    }
    char *display;
    size_t display_size;
    if (exist_index) {
        printf("index.html found\n");
        FILE *fp = fopen("./index.html", "r");
        if (!fp) {
            perror("fopen");
            exit(78);
        }
        struct stat statbuf;
        stat("./index.html", &statbuf);
        display = malloc(statbuf.st_size + 1);
        if (!display) {
            perror("malloc");
            exit(78);
        }
        display_size= fread(display, sizeof(char), statbuf.st_size / sizeof(char), fp);
        display[display_size] = '\0';
    } else {
        printf("index.html not found\n");
    }
    char *response200 = malloc(45 + display_size);
    sprintf(response200,
            "HTTP/1.0 200 OK\r\n"
            "Content-Type: text/html\r\n"
            "\r\n"
            "%s", display);
    printf("OK\n");
    printf("listening on port %d...\n", port);
    while (1) {
        int client = accept(server, NULL, NULL);
        if (client < 0) {
            perror("accept");
            exit(78);
        }
        write(client, response200, strlen(response200));
        close(client);
    }
    return 0;
}
