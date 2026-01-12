#include <common.h>
#include <jobs.h>

// gets the pid of the foreground job
pid_t get_fgpid() {
    for (int i = 0; i < MAX_JOBS; i++) {
        if (jobs[i].state == FG) {
            return jobs[i].pid;
        }
    }
    return 0;
}

// handles interruptions (CTRL-C)
void sigint_handler(int signo) {
    (void)signo;
    pid_t fg_pid = get_fgpid();
    if (fg_pid > 0) {
        kill(-fg_pid, SIGINT);
    }
}

// handles stop signals (CTRL-Z)
void sigtstp_handler(int signo) {
    (void)signo;
    pid_t fg_pid = get_fgpid();
    if (fg_pid > 0) {
        kill(-fg_pid, SIGTSTP);
    }
}

// handles quit signals (CTRL-\)
void sigquit_handler(int signo) {
    (void)signo;
    printf("Terminating after receipt of quit signal");
    exit(0);
}

// handles child processes when they exit or are stopped/continued
void sigchld_handler(int signo) {
    (void)signo;
    int status = 0;
    pid_t pid;
    sigset_t mask_all, mask_prev;

    sigfillset(&mask_all);

    // listen for exited, stopped or conitnued children
    while ((pid = waitpid(-1, &status, WNOHANG | WUNTRACED | WCONTINUED)) > 0) {
        int jid = get_jid(pid);

        if (jid > 0) {
            // child exited normally
            if (WIFEXITED(status)) {
                sigprocmask(SIG_BLOCK, &mask_all, &mask_prev);
                reset_job(jid);
                sigprocmask(SIG_SETMASK, &mask_prev, NULL);
            // child terminated by signal (kill)
            } else if (WIFSIGNALED(status)) {
                sigprocmask(SIG_BLOCK, &mask_all, &mask_prev);
                reset_job(jid);
                sigprocmask(SIG_SETMASK, &mask_prev, NULL);
                printf("Job [%d] (%d) terminated by signal %d\n", jid, pid, WTERMSIG(status));
            // child stopped by signal (CTRL-Z)
            } else if (WIFSTOPPED(status)) {
                jobs[jid-1].state = ST;
                printf("Job [%d] (%d) stopped by signal %d\n", jid, pid, WSTOPSIG(status));
            }
            // don't have to listen for continue signal because it is entered through terminal
        }
    }
}

// handles child process singalling
void setup_signals(void) {
    struct sigaction sa = {0};

    // setup Ctrl-C to fg process group
    sa.sa_handler = sigint_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGINT, &sa, NULL);

    // setup Ctrl-Z for fg process group
    sa.sa_handler = sigtstp_handler;
    sigaction(SIGTSTP, &sa, NULL);

    // reap and update jobs for sigchld (terminated/stopped/continued)
    sa.sa_handler = sigchld_handler;
    sigaction(SIGCHLD, &sa, NULL);

    // ctrl-\ → shell quits
    sa.sa_handler = sigquit_handler;
    sigaction(SIGQUIT, &sa, NULL);

}


