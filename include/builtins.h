#ifndef BUILTINS_H_
#define BUILTINS_H_

#include <sys/types.h>

#define INP_LEN 1024

void hop(int argc, char** argv);
void reveal(int argc, char** argv);
void add_to_log(const char* command);
void log_command(int argc, char** argv);
void load_log(void);
void activities(int argc, char *argv[]);
void ping(int argc, char *argv[]);

#endif // BUILTINS_H_
