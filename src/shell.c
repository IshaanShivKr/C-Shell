#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700

#include <stdio.h>
#include <stdlib.h>
#include "shell.h"
#include "parser.h"
#include "prompt.h"
#include "input.h"
#include "execute.h"
#include "builtins.h"
#include "state.h"
#include <signal.h>

void shell_init(void) {
    init_home_directory();
    init_state();

    // ############## LLM Generated Code Begins ##############

    struct sigaction sa_int = {0};
    sa_int.sa_handler = handle_sigint;
    sigaction(SIGINT, &sa_int, NULL);

    struct sigaction sa_tstp = {0};
    sa_tstp.sa_handler = handle_sigtstp;
    sigaction(SIGTSTP, &sa_tstp, NULL);

    // ############## LLM Generated Code Ends ##############

    load_log();
}

void shell_loop(void) {
    while (1) {
        display_prompt();
        fflush(stdout);
        
        char *input = get_input();
        if (!input) {
            continue;
        }

        add_to_log(input);

        update_job_statuses();

        ParsedInput *parsed = parse_input(input);
        free(input);

        if (parsed) {
            execute(parsed);
            free_parsed_input(parsed);
        }
    }
}

