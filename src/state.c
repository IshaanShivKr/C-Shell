#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "state.h"

char cwd[PATH_MAX];
char pwd[PATH_MAX];

void init_state() {
    pwd[0] = '\0';
    if (getcwd(cwd, PATH_MAX) == NULL) {
        perror("getcwd() failed");
        exit(EXIT_FAILURE);
    }
}

void update_state() {
    char temp[PATH_MAX];
    if (getcwd(temp, PATH_MAX) == NULL) {
        perror("getcwd() failed");
        exit(EXIT_FAILURE);
    }

    if (strcmp(temp, cwd) != 0) {
        strcpy(pwd, cwd);
    }

    strcpy(cwd, temp);
}