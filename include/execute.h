#ifndef EXECUTE_H_
#define EXECUTE_H_

#include <sys/types.h>
#include <stdbool.h>
#include "parser.h"

typedef struct {
    pid_t pid;
    char cmd_name[128];
    char state[16];
    bool is_background;
} Job;

void update_job_statuses(void);
void kill_all_jobs(void);
const Job* get_active_jobs(int* count);
void execute(ParsedInput* input);
void handle_sigint(int signo);
void handle_sigtstp(int signo);

#endif // EXECUTE_H_
