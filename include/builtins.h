#include <common.h>
#include <jobs.h>

pid_t get_fgpid();
void sigint_handler(int signo);
void sigtstp_handler(int signo);
void sigquit_handler(int signo);
void sigchld_handler(int signo);
void setup_signals(void);
