#ifndef PARSER_H_
#define PARSER_H_

#include <stdbool.h>

typedef struct {
    int argc;
    char** argv;
    char* input;
    char* output;
    bool append;
} Command;

typedef struct {
    int count;
    Command* cmds;
} CmdGroup;

typedef struct {
    int count;
    CmdGroup* groups;
    bool* background;
} ParsedInput;

ParsedInput* parse_input(const char* input);

void free_parsed_input(ParsedInput* input);

#endif // PARSER_H_
