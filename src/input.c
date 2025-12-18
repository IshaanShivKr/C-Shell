#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <fcntl.h>
#include "input.h"
#include "execute.h"

#define INP_LEN 1024

static char* read_input() {
    char buffer[INP_LEN];

    if (fgets(buffer, INP_LEN, stdin) == NULL) {
        if (feof(stdin)) {
            printf("logout\n");
            kill_all_jobs();
            exit(EXIT_SUCCESS);
        } else {
            perror("fgets failed");
            exit(EXIT_FAILURE);
        }
    }

    size_t len = strlen(buffer);

    if (len == 1 && buffer[0] == '\n') {
        return NULL;
    }

    if (buffer[len - 1] != '\n') {
        fprintf(stderr, "Input exceeded maximum length\n");

        int c;
        while ((c = getchar()) != '\n' && c != EOF);
        
        return NULL;
    }

    buffer[len - 1] = '\0';
    --len;

    char* raw_input = (char*)calloc(len + 1, sizeof(char));
    if (raw_input == NULL) {
        perror("calloc() failed");
        exit(EXIT_FAILURE);
    }

    strcpy(raw_input, buffer);

    return raw_input;
}

static char* clean_input(char* raw_input, int len) {
    char* input = (char*)calloc(len + 1, sizeof(char));
    if (input == NULL) {
        perror("calloc() failed");
        free(raw_input);
        exit(EXIT_FAILURE);
    }

    int i = 0, j = 0;
    while (raw_input[i] == ' ' || raw_input[i] == '\t' || raw_input[i] == '\r') {
        ++i;
    }

    bool space = false;

    while (i < len) {
        if (raw_input[i] == ' ' || raw_input[i] == '\t' || raw_input[i] == '\r') {
            space = true;
            ++i;
        } else {
            if (space && j > 0) {
                input[j++] = ' ';
                space = false;
            }
            input[j++] = raw_input[i++];
        }
    }

    while (j > 0 && input[j - 1] == ' ') {
        --j;
    }
    input[j] = '\0';

    return input;
}

char* get_input() {
    char* raw_input = read_input();
    if (raw_input == NULL) {
        return NULL;
    }

    size_t len = strlen(raw_input);
    char* input = clean_input(raw_input, len);

    free(raw_input);
    return input;
}
