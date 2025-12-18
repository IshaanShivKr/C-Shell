#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <dirent.h>
#include <libgen.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>
#include "builtins.h"
#include "parser.h"
#include "execute.h"
#include "state.h"

#define MAX_LOG 15
#define LOG_FILE "./shell/log.txt"

static char* command_log[MAX_LOG];
static int log_count = 0;

static int cmp(const void* a, const void* b) {
    return strcmp(*(const char**)a, *(const char**)b);
}

void hop(int argc, char** argv) {
    if (argc == 1) {
        if (chdir(shell_home) == -1) {
            printf("No such directory!\n");
            return;
        }
        update_state();
        return;
    }

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "~") == 0) {
            if (chdir(shell_home) == -1) {
                printf("No such directory!\n");
                return;
            }
        } else if (strcmp(argv[i], ".") == 0) {
            continue;
        } else if (strcmp(argv[i], "..") == 0) {
            if (chdir("..") == -1) {
                printf("No such directory!\n");
                return;
            }
        } else if (strcmp(argv[i], "-") == 0) {
            if (pwd[0] == '\0') {
                continue;
            }
            if (chdir(pwd) == -1) {
                printf("No such directory!\n");
                return;
            }            
        } else {
            if (chdir(argv[i]) == -1) {
                printf("No such directory!\n");
                return;
            }
        }
        
        update_state();
    }
}

void reveal(int argc, char** argv) {
    bool list_all = false, line_by_line = false;
    char* target_path = NULL;

    int arg_count = 0;
    for (int i = 1; i < argc; ++i) {
    if (strcmp(argv[i], "-") == 0) {
        arg_count++;
        if (arg_count > 1) {
            printf("reveal: Invalid Syntax!\n");
            return;
        }
        target_path = argv[i];
    } else if (argv[i][0] == '-') {
        for (int j = 1; argv[i][j] != '\0'; j++) {
            if (argv[i][j] == 'a') {
                list_all = true;
            } else if (argv[i][j] == 'l') {
                line_by_line = true;
            }
        }
    } else {
        arg_count++;
        if (arg_count > 1) {
            printf("reveal: Invalid Syntax!\n");
            return;
        }
        target_path = argv[i];
    }
}

    char directory[PATH_MAX];
    if (target_path == NULL || strcmp(target_path, ".") == 0) {
        strcpy(directory, cwd);
    } else if (strcmp(target_path, "~") == 0) {
        strcpy(directory, shell_home);
    } else if (strcmp(target_path, "..") == 0) {
        char temp[PATH_MAX];
        strcpy(temp, cwd);
        strcpy(directory, dirname(temp));
    } else if (strcmp(target_path, "-") == 0) {
        if (pwd[0] == '\0') {
            printf("No such directory!\n");
            return;
        }
        strcpy(directory, pwd);
    } else {
        strcpy(directory, target_path);
    }

    DIR* dir = opendir(directory);
    if (dir == NULL) {
        printf("No such directory!\n");
        return;
    }

    int count = 0;
    int capacity = 16;
    char** entries = (char**)malloc(capacity * sizeof(char*));
    if (entries == NULL) {
        perror("reveal failed: malloc()");
        closedir(dir);
        return;
    }

    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (!list_all && entry->d_name[0] == '.') {
            continue;
        }

        if (count >= capacity) {
            capacity *= 2;
            char** tmp = (char**)realloc(entries, capacity * sizeof(char*));
            if (tmp == NULL) {
                perror("reveal failed: realloc()");
                for (int i = 0; i < count; ++i) {
                    free(entries[i]);
                }
                free(entries);
                closedir(dir);
                return;
            }
            entries = tmp;
        }

        entries[count] = strdup(entry->d_name);
        if (entries[count] == NULL) {
            perror("reveal failed: strdup");
            for (int i = 0; i < count; ++i) {
                free(entries[i]);
            }
            free(entries);
            closedir(dir);
            return;
        }

        ++count;
    }

    closedir(dir);

    qsort(entries, count, sizeof(char*), cmp);

    for (int i = 0; i < count; ++i) {
        printf("%s", entries[i]);
        if (line_by_line) {
            printf("\n");
        } else {
            if (i < count - 1) {
                printf(" ");
            }
        }
        free(entries[i]);
    }
    if (!line_by_line && count > 0) {
        printf("\n");
    }

    free(entries);
}

// ############## LLM Generated Code Begins ##############

static void save_log() {
    FILE* file = fopen(LOG_FILE, "w");
    if (!file) return;

    for (int i = 0; i < log_count; i++) {
        fprintf(file, "%s\n", command_log[i]);
    }
    fclose(file);
}

void load_log(void) {
    FILE* file = fopen(LOG_FILE, "r");
    if (!file) return;

    char* line = NULL;
    size_t len = 0;
    while (getline(&line, &len, file) != -1) {
        line[strcspn(line, "\n")] = 0;
        if (log_count < MAX_LOG) {
            command_log[log_count++] = strdup(line);
        }
    }
    free(line);
    fclose(file);
}

void add_to_log(const char* command) {
    if (strncmp(command, "log", 3) == 0 && (command[3] == ' ' || command[3] == '\0')) {
        return;
    }

    if (log_count > 0 && strcmp(command_log[log_count - 1], command) == 0) {
        return;
    }

    if (log_count == MAX_LOG) {
        free(command_log[0]);
        for (int i = 0; i < MAX_LOG - 1; i++) {
            command_log[i] = command_log[i + 1];
        }
        log_count--;
    }

    command_log[log_count++] = strdup(command);
    save_log();
}

void log_command(int argc, char** argv) {
    if (argc == 1) {
        for (int i = 0; i < log_count; i++) {
            printf("%s\n", command_log[i]);
        }
        return;
    }

    if (argc == 2 && strcmp(argv[1], "purge") == 0) {
        for (int i = 0; i < log_count; i++) {
            free(command_log[i]);
            command_log[i] = NULL;
        }
        log_count = 0;
        save_log();
        return;
    }

    if (argc == 3 && strcmp(argv[1], "execute") == 0) {
        char* endptr;
        long index = strtol(argv[2], &endptr, 10);

        if (*endptr != '\0' || index < 1 || index > log_count) {
            printf("log: Invalid index\n");
            return;
        }

        const char* command_to_run = command_log[log_count - index];
        printf("Executing: %s\n", command_to_run);

        char* input_copy = strdup(command_to_run);
        if (input_copy) {
            ParsedInput* parsed = parse_input(input_copy);
            free(input_copy);
            if (parsed) {
                execute(parsed);
                free_parsed_input(parsed);
            }
        }
        return;
    }

    printf("log: Invalid syntax\n");
}

static int compare_jobs(const void* a, const void* b) {
    const Job* job_a = *(const Job**)a;
    const Job* job_b = *(const Job**)b;
    return strcmp(job_a->cmd_name, job_b->cmd_name);
}

void activities(int argc, char *argv[]) {
    int count;
    const Job* jobs = get_active_jobs(&count);

    if (count == 0) {
        return;
    }

    const Job** sorted_job_pointers = malloc(count * sizeof(Job*));
    if (!sorted_job_pointers) {
        perror("activities: malloc failed");
        return;
    }

    for (int i = 0; i < count; i++) {
        sorted_job_pointers[i] = &jobs[i];
    }

    qsort(sorted_job_pointers, count, sizeof(Job*), compare_jobs);

    for (int i = 0; i < count; i++) {
        printf("[%d] : %s - %s\n",
                sorted_job_pointers[i]->pid,
                sorted_job_pointers[i]->cmd_name,
                sorted_job_pointers[i]->state);
    }

    free(sorted_job_pointers);
}

void ping(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Invalid syntax!\n");
        return;
    }

    char* endptr_pid;
    char* endptr_sig;
    long pid = strtol(argv[1], &endptr_pid, 10);
    long signal_number = strtol(argv[2], &endptr_sig, 10);

    if (*endptr_pid != '\0' || *endptr_sig != '\0') {
        printf("Invalid syntax!\n");
        return;
    }

    int actual_signal = signal_number % 32;

    if (kill((pid_t)pid, actual_signal) == -1) {
        if (errno == ESRCH) {
            printf("No such process found\n");
        } else {
            perror("ping failed");
        }
    } else {
        printf("Sent signal %ld to process with pid %ld\n", signal_number, pid);
    }
}

// ############## LLM Generated Code Ends ##############