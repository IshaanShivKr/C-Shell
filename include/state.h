#ifndef STATE_H_
#define STATE_H_

#define PATH_MAX 4096

extern char cwd[PATH_MAX];
extern char pwd[PATH_MAX];
extern char shell_home[PATH_MAX];

void init_state();
void update_state();

#endif // STATE_H_
