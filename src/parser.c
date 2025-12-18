#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <fcntl.h>
#include "parser.h"

static bool parse_shell_command(const char* input, ParsedInput* result);
static const char* parse_command_group(const char* cursor, CmdGroup* group);
static const char* parse_atomic_command(const char* cursor, Command* command);
static void free_command(Command* cmd);
static void free_cmd_group(CmdGroup* group);

static void free_command(Command* cmd) {
    if (!cmd) return;
    for (int i = 0; i < cmd->argc; ++i) free(cmd->argv[i]);
    free(cmd->argv);
    free(cmd->input);
    free(cmd->output);
    memset(cmd, 0, sizeof(Command));
}

static void free_cmd_group(CmdGroup* group) {
    if (!group) return;
    for (int i = 0; i < group->count; ++i) free_command(&group->cmds[i]);
    free(group->cmds);
    memset(group, 0, sizeof(CmdGroup));
}

void free_parsed_input(ParsedInput* p) {
    if (!p) return;
    if (p->groups) {
        for (int i = 0; i < p->count; ++i) free_cmd_group(&p->groups[i]);
        free(p->groups);
    }
    free(p->background);
    free(p);
}

static const char* skip_whitespace(const char* str) {
    if (*str == ' ') return str + 1;
    return str;
}

static const char* find_token_end(const char* start) {
    const char* cursor = start;
    char quote_char = 0;

    if (*cursor == '\'' || *cursor == '"') {
        quote_char = *cursor;
        cursor++;
        while (*cursor && *cursor != quote_char) {
            cursor++;
        }
        if (*cursor == quote_char) {
            cursor++;
        }
    } else {
        while (*cursor && !strchr(" |&;<>", *cursor)) {
            cursor++;
        }
    }
    return cursor;
}

static char* create_token_string(const char* start, const char* end) {
    if (start >= end) return NULL;
    if ((*start == '"' && *(end - 1) == '"') || (*start == '\'' && *(end - 1) == '\'')) {
        start++;
        end--;
    }
    if (start >= end) return NULL;

    size_t len = end - start;
    char* token_str = (char*)malloc(len + 1);
    if (!token_str) return NULL;
    memcpy(token_str, start, len);
    token_str[len] = '\0';
    return token_str;
}

// ############## LLM Generated Code Begins ##############

static const char* parse_atomic_command(const char* cursor, Command* command) {
    memset(command, 0, sizeof(Command));

    while (*cursor && !strchr("|&;", *cursor)) {
        cursor = skip_whitespace(cursor);
        if (!*cursor || strchr("|&;", *cursor)) break;

        char redirect_char = *cursor;

        if (redirect_char == '<' || redirect_char == '>') {
            cursor++;
            bool is_append = false;
            if (redirect_char == '>' && *cursor == '>') {
                is_append = true;
                cursor++;
            }
            cursor = skip_whitespace(cursor);
            if (!*cursor || strchr("|&;<>", *cursor)) return NULL;

            const char* name_end = find_token_end(cursor);
            char* name = create_token_string(cursor, name_end);
            if (!name) return NULL;
            
            if (redirect_char == '<') {
                int fd = open(name, O_RDONLY);
                if (fd < 0) {
                    printf("No such file or directory\n");
                    free(name);
                    return NULL;
                }
                close(fd);

                
                free(command->input);
                command->input = name;
            } else {
                int flags = O_WRONLY | O_CREAT;
                flags |= is_append ? O_APPEND : O_TRUNC;
                
                int fd = open(name, flags, 0644);
                if (fd < 0) {
                    printf("Unable to create file for writing\n");
                    free(name);
                    return NULL;
                }
                close(fd);
                
                free(command->output);
                command->output = name;
                command->append = is_append;
            }
            cursor = name_end;
        } else {
            const char* arg_end = find_token_end(cursor);
            char* arg = create_token_string(cursor, arg_end);
            if (!arg) return NULL;

            char** new_argv = realloc(command->argv, (command->argc + 2) * sizeof(char*));
            if (!new_argv) { free(arg); return NULL; }
            command->argv = new_argv;
            command->argv[command->argc++] = arg;
            command->argv[command->argc] = NULL;
            cursor = arg_end;
        }
    }
    return command->argc > 0 ? cursor : NULL;
}

static const char* parse_command_group(const char* cursor, CmdGroup* group) {
    memset(group, 0, sizeof(CmdGroup));
    while (*cursor && !strchr("&;", *cursor)) {
        Command cmd;
        const char* next_cursor = parse_atomic_command(cursor, &cmd);
        if (!next_cursor) { free_cmd_group(group); return NULL; }
        
        Command* new_cmds = realloc(group->cmds, (group->count + 1) * sizeof(Command));
        if (!new_cmds) { free_command(&cmd); free_cmd_group(group); return NULL; }
        group->cmds = new_cmds;
        group->cmds[group->count++] = cmd;
        
        cursor = skip_whitespace(next_cursor);
        if (*cursor == '|') {
            cursor++;
            cursor = skip_whitespace(cursor);
        } else {
            break;
        }
    }
    return group->count > 0 ? cursor : NULL;
}

static bool parse_shell_command(const char* input, ParsedInput* result) {
    const char* cursor = input;
    while (*cursor) {
        CmdGroup group;
        const char* next_cursor = parse_command_group(cursor, &group);
        if (!next_cursor) return result->count > 0;

        CmdGroup* new_groups = realloc(result->groups, (result->count + 1) * sizeof(CmdGroup));
        bool* new_bg = realloc(result->background, (result->count + 1) * sizeof(bool));
        if (!new_groups || !new_bg) { free_cmd_group(&group); return false; }
        
        result->groups = new_groups;
        result->background = new_bg;
        result->groups[result->count] = group;
        result->background[result->count] = false;
        result->count++;
        
        cursor = skip_whitespace(next_cursor);
        if (*cursor == '&' || *cursor == ';') {
            if (*cursor == '&') {
                result->background[result->count - 1] = true;
            }
            cursor++;
            cursor = skip_whitespace(cursor);
        }
    }
    return result->count > 0;
}

static bool pre_validate_input(const char* input) {
    size_t len = strlen(input);
    if (len == 0) return false;
    if (strchr("|&;", input[0])) return false;
    if (input[len - 1] == ';') return false;

    for (size_t i = 0; i < len - 1; ++i) {
        if (strchr("|&;", input[i])) {
            const char* next_char = skip_whitespace(&input[i+1]);
            if (!*next_char || strchr("|&;", *next_char)) return false;
        }
    }
    return true;
}

// ############## LLM Generated Code Ends ##############

ParsedInput* parse_input(const char* input) {
    if (!input || !pre_validate_input(input)) {
        printf("Invalid Syntax!\n");
        return NULL;
    }

    ParsedInput* result = calloc(1, sizeof(ParsedInput));
    if (!result) {
        perror("calloc failed");
        return NULL;
    }
    
    if (!parse_shell_command(input, result)) {
        free_parsed_input(result);
        printf("Invalid Syntax!\n");
        return NULL;
    }
    
    return result;
}
