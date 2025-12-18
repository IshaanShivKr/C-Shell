#ifndef PROMPT_H_
#define PROMPT_H_

#define PATH_MAX 4096

extern char shell_home[PATH_MAX];

void init_home_directory();
void display_prompt();

#endif // PROMPT_H_
