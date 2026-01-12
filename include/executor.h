#include <common.h>

void make_bgfg(char **my_argv, int bgfg);
int builtin_cmd(char **my_argv);
void print_help();
void ls();
void echo(char **my_argv);
void pwd();
void add_job(pid_t pid, char **my_argv, int background);
void listjobs();
void build_cmd(char** my_argv, char *cmd);
void execute(char **my_argv);

