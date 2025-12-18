// ############## LLM Generated Code Begins ##############

#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/wait.h>
#include <stdbool.h>
#include <signal.h>

#include "execute.h"
#include "parser.h"
#include "builtins.h"

static void execute_pipeline(CmdGroup* group, bool is_background);
static bool is_parent_builtin(const char* cmd_name);
static void run_parent_builtin(Command* cmd);

static Job* active_jobs = NULL;
static int job_count = 0;
static int job_capacity = 0;

volatile sig_atomic_t foreground_pgid = 0;

static void add_job(pid_t pid, Command* cmd, bool is_background) {
    if (job_count == job_capacity) {
        job_capacity = (job_capacity == 0) ? 16 : job_capacity * 2;
        active_jobs = realloc(active_jobs, job_capacity * sizeof(Job));
        if (!active_jobs) {
            perror("realloc");
            exit(EXIT_FAILURE);
        }
    }

    active_jobs[job_count].pid = pid;
    active_jobs[job_count].cmd_name[0] = '\0';
    size_t remaining = sizeof(active_jobs[0].cmd_name) - 1;
    for (int i = 0; i < cmd->argc && remaining > 0; i++) {
        const char *part = cmd->argv[i];
        if (i > 0) {
            if (remaining == 0) break;
            strncat(active_jobs[job_count].cmd_name, " ", remaining);
            if (remaining > 0) remaining = sizeof(active_jobs[0].cmd_name) - 1 - strlen(active_jobs[job_count].cmd_name);
        }
        strncat(active_jobs[job_count].cmd_name, part, remaining);
        remaining = sizeof(active_jobs[0].cmd_name) - 1 - strlen(active_jobs[job_count].cmd_name);
    }
    if (is_background && remaining > 3) {
        strncat(active_jobs[job_count].cmd_name, " &", remaining);
    }
    strcpy(active_jobs[job_count].state, "Running");
    active_jobs[job_count].is_background = is_background;
    ++job_count;
}

void update_job_statuses() {
    for (int i = 0; i < job_count; ++i) {
        int status;
        pid_t result = waitpid(active_jobs[i].pid, &status, WNOHANG | WUNTRACED | WCONTINUED);

        if (result > 0) {
            if (WIFEXITED(status) || WIFSIGNALED(status)) {
                if (active_jobs[i].is_background) {
                    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
                        printf("%s with pid %d exited normally\n", active_jobs[i].cmd_name, active_jobs[i].pid);
                    } else {
                        printf("%s with pid %d exited abnormally\n", active_jobs[i].cmd_name, active_jobs[i].pid);
                    }
                    fflush(stdout);
                }

                --job_count;
                if (i < job_count) {
                    memmove(&active_jobs[i], &active_jobs[i + 1], (job_count - i) * sizeof(*active_jobs));
                }
                --i;
            } else if (WIFSTOPPED(status)) {
                strcpy(active_jobs[i].state, "Stopped");
            } else if (WIFCONTINUED(status)) {
                strcpy(active_jobs[i].state, "Running");
            }
        }
    }
}

void kill_all_jobs(void) {
    for (int i = 0; i < job_count; i++) {
        kill(active_jobs[i].pid, SIGKILL);
    }
}

const Job* get_active_jobs(int* count) {
    *count = job_count;
    return active_jobs;
}

static int find_job_index_by_pid(pid_t pid) {
    for (int i = 0; i < job_count; i++) {
        if (active_jobs[i].pid == pid) {
            return i;
        }
    }
    return -1;
}

static int resolve_job_index_from_args(int argc, char **argv) {
    if (job_count == 0) return -1;
    if (argc == 1) {
        return job_count - 1;
    }
    if (argc == 2) {
        char *endptr = NULL;
        long job_num = strtol(argv[1], &endptr, 10);
        if (*argv[1] == '\0' || *endptr != '\0') return -1;
        if (job_num < 1 || job_num > job_count) return -1;
        return (int)(job_num - 1);
    }
    return -1;
}

static void remove_job_at_index(int index) {
    if (index < 0 || index >= job_count) return;
    --job_count;
    if (index < job_count) {
        memmove(&active_jobs[index], &active_jobs[index + 1], (job_count - index) * sizeof(*active_jobs));
    }
}

static void handle_redirection(Command* cmd) {
    if (cmd->input) {
        int in_fd = open(cmd->input, O_RDONLY);
        if (in_fd < 0) {
            printf("No such file or directory\n");
            exit(EXIT_FAILURE);
        }

        if (dup2(in_fd, STDIN_FILENO) < 0) {
            perror("dup2 for input failed");
            exit(EXIT_FAILURE);
        }

        close(in_fd);
    }

    if (cmd->output) {
        int flags = O_WRONLY | O_CREAT;
        if (cmd->append) {
            flags |= O_APPEND;
        } else {
            flags |= O_TRUNC;
        }
        int out_fd = open(cmd->output, flags, 0644);
        if (out_fd < 0) {
            printf("Unable to create file for writing\n");
            exit(EXIT_FAILURE);
        }
        if (dup2(out_fd, STDOUT_FILENO) < 0) {
            perror("dup2 for output failed");
            exit(EXIT_FAILURE);
        }
        close(out_fd);
    }
}

static void launch_command(Command* cmd) {
    handle_redirection(cmd);

    if (strcmp(cmd->argv[0], "reveal") == 0 ||
        strcmp(cmd->argv[0], "activities") == 0 ||
        strcmp(cmd->argv[0], "ping") == 0) {
        if (strcmp(cmd->argv[0], "reveal") == 0) {
            reveal(cmd->argc, cmd->argv);
        } else if (strcmp(cmd->argv[0], "activities") == 0) {
            activities(cmd->argc, cmd->argv);
        } else {
            ping(cmd->argc, cmd->argv);
        }
        exit(EXIT_SUCCESS);
    }

    execvp(cmd->argv[0], cmd->argv);
    
    if (errno == ENOENT) {
        printf("Command not found!\n");
    } else {
        perror(cmd->argv[0]);
    }
    exit(EXIT_FAILURE);
}

static void execute_pipeline(CmdGroup* group, bool is_background) {
    int num_cmds = group->count;
    if (num_cmds == 0) {
        return;
    }

    if (num_cmds == 1 && is_parent_builtin(group->cmds[0].argv[0])) {
        run_parent_builtin(&group->cmds[0]);
        return;
    }

    int in_fd = STDIN_FILENO;
    pid_t pids[num_cmds];
    pid_t pgid = 0;

    for (int i = 0; i < num_cmds; ++i) {
        int pipe_fds[2];
        if (i < num_cmds - 1) {
            if (pipe(pipe_fds) < 0) {
                perror("pipe failed");
                return;
            }
        }

        pids[i] = fork();
        if (pids[i] < 0) {
            perror("fork failed");
            return;
        }

        if (pids[i] == 0) {
            setpgid(0, pgid);
            signal(SIGINT, SIG_DFL);
            signal(SIGTSTP, SIG_DFL);

            if (i > 0) {
                dup2(in_fd, STDIN_FILENO);
                close(in_fd);
            }
            if (i < num_cmds - 1) {
                close(pipe_fds[0]);
                dup2(pipe_fds[1], STDOUT_FILENO);
                close(pipe_fds[1]);
            }
            launch_command(&group->cmds[i]);
        } else {
            if (pgid == 0) {
                pgid = pids[i];
            }
            setpgid(pids[i], pgid);

            add_job(pids[i], &group->cmds[i], is_background);
            if (i > 0) {
                close(in_fd);
            }
            if (i < num_cmds - 1) {
                close(pipe_fds[1]);
                in_fd = pipe_fds[0];
            }
        }
    }

    if (num_cmds > 1) {
        close(in_fd);
    }

    if (!is_background) {
        foreground_pgid = pgid;

        bool any_stopped = false;
        for (int i = 0; i < num_cmds; i++) {
            int status;
            pid_t child_pid;

            do {
                child_pid = waitpid(pids[i], &status, WUNTRACED);
            } while (child_pid == -1 && errno == EINTR);

            if (child_pid > 0 && WIFSTOPPED(status)) {
                int job_index = find_job_index_by_pid(child_pid);
                if (job_index != -1) {
                    strcpy(active_jobs[job_index].state, "Stopped");
                    if (i == 0) {
                        printf("\n[%d] Stopped %s\n", job_index + 1, active_jobs[job_index].cmd_name);
                        fflush(stdout);
                    }
                }
                any_stopped = true;
                break;
            }
        }
        foreground_pgid = 0;
        if (any_stopped) {
            return;
        }
    }
}

void execute(ParsedInput* input) {
    if (!input || input->count == 0) {
        return;
    }

    for (int i = 0; i < input->count; i++) {
        CmdGroup* group = &input->groups[i];
        bool is_background = input->background[i];
        execute_pipeline(group, is_background);

        if (is_background) {
            if (job_count > 0) {
                printf("[%d] %d\n", job_count, active_jobs[job_count - 1].pid);
            }
        }
    }
}

static bool is_parent_builtin(const char* cmd_name) {
    return strcmp(cmd_name, "hop") == 0 ||
            strcmp(cmd_name, "log") == 0 ||
            strcmp(cmd_name, "bg") == 0 ||
            strcmp(cmd_name, "fg") == 0;
}

static void run_parent_builtin(Command* cmd) {
    if (strcmp(cmd->argv[0], "hop") == 0) {
        hop(cmd->argc, cmd->argv);
    } else if (strcmp(cmd->argv[0], "log") == 0) {
        log_command(cmd->argc, cmd->argv);
    } else if (strcmp(cmd->argv[0], "bg") == 0) {
        int idx = resolve_job_index_from_args(cmd->argc, cmd->argv);
        if (idx < 0) {
            printf("No such job\n");
            return;
        }
        if (strcmp(active_jobs[idx].state, "Stopped") == 0) {
            if (kill(active_jobs[idx].pid, SIGCONT) == -1) {
                perror("bg: SIGCONT failed");
                return;
            }
            strcpy(active_jobs[idx].state, "Running");
            printf("[%d] %s &\n", idx + 1, active_jobs[idx].cmd_name);
        } else {
            printf("Job already running\n");
        }
    } else if (strcmp(cmd->argv[0], "fg") == 0) {
        int idx = resolve_job_index_from_args(cmd->argc, cmd->argv);
        if (idx < 0) {
            printf("No such job\n");
            return;
        }

        printf("%s\n", active_jobs[idx].cmd_name);

        if (strcmp(active_jobs[idx].state, "Stopped") == 0) {
            if (kill(active_jobs[idx].pid, SIGCONT) == -1) {
                perror("fg: SIGCONT failed");
                return;
            }
            strcpy(active_jobs[idx].state, "Running");
        }

        int status;
        pid_t child_pid;
        do {
            child_pid = waitpid(active_jobs[idx].pid, &status, WUNTRACED);
        } while (child_pid == -1 && errno == EINTR);

        if (child_pid > 0) {
            if (WIFSTOPPED(status)) {
                strcpy(active_jobs[idx].state, "Stopped");
            } else if (WIFEXITED(status) || WIFSIGNALED(status)) {
                remove_job_at_index(idx);
            }
        }
    }
}

void handle_sigint(int signo) {
    if (foreground_pgid > 0) {
        kill(-foreground_pgid, SIGINT);
    }
}

void handle_sigtstp(int signo) {
    if (foreground_pgid > 0) {
        kill(-foreground_pgid, SIGTSTP);
    }
}

// ############## LLM Generated Code Begins ##############