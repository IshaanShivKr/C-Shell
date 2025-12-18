#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "prompt.h"

#define SYS_NAME_LEN 256
#define PATH_MAX 4096

char shell_home[PATH_MAX];

void init_home_directory() {
    if (getcwd(shell_home, PATH_MAX) == NULL) {
        perror("getcwd() failed");
        exit(EXIT_FAILURE);
    }
}

static char* get_username() {
    char* username = getlogin();
    if (username == NULL) {
        perror("getlogin() failed");
        exit(EXIT_FAILURE);
    }
    return username;
}

static void get_system_name(char* hostname) {
    int result = gethostname(hostname, SYS_NAME_LEN);
    if (result == -1) {
        perror("gethostname() failed");
        exit(EXIT_FAILURE);
    }
}

static char* get_path() {
    char* path = getcwd(NULL, 0);
    if (path == NULL) {
        perror("getcwd() failed");
        exit(EXIT_FAILURE);
    }

    size_t home_len = strlen(shell_home);

    if (strncmp(path, shell_home, home_len) == 0) {
        if (path[home_len] == '/' || path[home_len] == '\0') {
            char* relative_path = (char*)malloc(strlen(path) - home_len + 2);
            if (relative_path == NULL) {
                perror("Malloc failed");
                exit(EXIT_FAILURE);
            }

            relative_path[0] = '~';
            strcpy(relative_path + 1, path + home_len);
            free(path);
            return relative_path;
        }
    }

    return path;
}

void display_prompt() {
    char* username = get_username();
    char hostname[SYS_NAME_LEN];
    get_system_name(hostname);
    char* path = get_path();

    printf("<%s@%s:%s> ", username, hostname, path);
    fflush(stdout);

    free(path);
}
