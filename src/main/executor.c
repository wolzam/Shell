#include <executor.h>
#include <builtins.h>

int sleep_flag = 0;

// brings a stopped job (by ctrl-z) into the background or foreground
void make_bgfg(char **my_argv, int bgfg) {
    if (my_argv[1] != NULL && my_argv[1][0] == '%') {
        int jid = atoi(my_argv[1] + 1);
        jobs[jid - 1].state = bgfg;
        kill(-jobs[jid - 1].pid, SIGCONT);
        pid_t pid = jobs[jid - 1].pid;
        // emits new prompt or waits
        if (bgfg == BG) {
            printf("[bg] continued pid %d jid %d\n", pid, get_jid(pid));
        } else {
            printf("[fg] continued pid %d jid %d\n", pid, get_jid(pid));
            sigset_t mask;
            sigemptyset(&mask);
            while (pid == get_fgpid(jobs)) {
                sigsuspend(&mask);
            }
            sigprocmask(SIG_SETMASK, &mask, NULL);
        }
    } else {
        fprintf(stderr, "bg/fg: usage bg/fg %%<jid>\n");
    }
}

// checks if command is a builting job
int builtin_cmd(char **my_argv) {
    if (strcmp(my_argv[0], "quit") == 0 || strcmp(my_argv[0], "q") == 0) {
        exit(0);
    } else if (strcmp(my_argv[0], "h") == 0 || strcmp(my_argv[0], "help") == 0) {
        print_help(my_argv);
        return 1;
    } else if (strcmp(my_argv[0], "ls") == 0) {
        ls(my_argv);
        return 1;
    } else if (strcmp(my_argv[0], "echo") == 0) {
        echo(my_argv);
        return 1;
    } else if (strcmp(my_argv[0], "pwd") == 0) {
        pwd();
        return 1;
    } else if (strcmp(my_argv[0], "lj") == 0 || strcmp(my_argv[0], "listjobs") == 0) {
        listjobs();
        return 1;
    } else if (strcmp(my_argv[0], "cd") == 0) {
        if (my_argv[1] == NULL) {
            fprintf(stderr, "cd: missing argument\n");
        } else if (chdir(my_argv[1]) != 0) {
            perror("cd");
        }
        return 1;
    } else if (strcmp(my_argv[0], "kill") == 0 || strcmp(my_argv[0], "k") == 0) {
        if (my_argv[1] == NULL || my_argv[1][0] != '%') {
            fprintf(stderr, "kill: usage kill/k %%<jid|pid>\n");
        } else {
            int id = atoi(my_argv[1] + 1);
            for (int i = 0; i < MAX_JOBS; i++) {
                if ((jobs[i].jid == id && jobs[i].pid != 0) || jobs[i].pid == id) {
                    int j = jobs[id - 1].jid;
                    int p = jobs[id - 1].pid;
                    killpg(-jobs[i].pid, SIGTERM);
                    
                    reset_job(jobs[i].jid);
                    printf("Job [%d] (%d) terminated by signal %d\n", j, p, SIGTERM);
                    break;
                }
            }
        }
        return 1;
    } else if (strcmp(my_argv[0], "bg") == 0) {
        make_bgfg(my_argv, BG);
        return 1;
    } else if (strcmp(my_argv[0], "fg") == 0) {
        make_bgfg(my_argv, FG);
        return 1;
    } else if (strcmp(my_argv[0], "sleep") == 0) {
        my_argv[0] = "./bin/test/wait";
        sleep_flag = 1;
        // if (strcmp(my_argv[2], "&") == 0) {
        //     my_argv[2] = "&";
        // }
        return 0;
    }
    return 0;
}

// help menu
void print_help() {
    printf("%s\n", "valid builitin commands for my_shell: ");
    printf("%s\n", "help/h: displays help options");
    printf("%s\n", "ls: lists contents in current directory");
    printf("%s\n", "echo: echo prints following command string");
    printf("%s\n", "cd: change current working directory");
    printf("%s\n", "pwd: prints current working directory");
    printf("%s\n", "listjobs/lj: prints the current jobs (can print foreground jobs if interrupted)");
    printf("%s\n", "kill/k %<int job id>: stops a current job in the jobs array");
    printf("%s\n", "bg %<int job id>: runs an interrupted job in the background)");
    printf("%s\n", "fg %<int job id>: runs an interrupted job in the foreground)");
    printf("%s\n", "sleep <int>: delays program for input amount of seconds");
    printf("\n");
    printf("%s\n", "interruption options");
    printf("%s\n", "CTRL-Z: stops (pauses) foreground job");
    printf("%s\n", "CTRL-\\ kills current foreground job and exits shell");
    printf("%s\n", "CTRL-C: kills foreground job");
    printf("%s\n", "CTRL-D: exits shell");
}

// list conents in current directory
void ls() {
    DIR *dir = opendir(".");
    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        printf("%s\n", entry->d_name);
    }

    closedir(dir);
}

// echo prints following command string
void echo(char **my_argv) {
    int i = 1;
    while (my_argv[i] != NULL) {
        printf("%s", my_argv[i]);
        if (my_argv[i + 1] != NULL)
            printf(" ");
        i++;
    }
    printf("\n");
}

// prints current working directory
void pwd() {
    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        perror("pwd");
        return;
    }
    printf("%s\n", cwd);
}

// adds a job to jobs with jid, pid, state and command
void add_job(pid_t pid, char **my_argv, int background) {

    size_t total_len = 0;

    int len = 0;
    for (int i = 0; my_argv[i]; i++) {
        total_len += strlen(my_argv[i]) + 1;
        len++;
    }

    // add background if background command
    if (background) {
        my_argv[len] = "&";    
        total_len++;
    }

    char *cmd = malloc(total_len);
    build_cmd(my_argv, cmd);

    if (background) {
        my_argv[len] = NULL;
        total_len--;    
    }

    // adds job to first available position
    for (int i = 0; i < MAX_JOBS; i++) {
        if (jobs[i].pid == 0) {
            jobs[i].pid = pid;
            jobs[i].jid = get_new_jid();
            if (jobs[i].jid < 0) {
                fprintf(stderr, "shell jobs array is full");
                exit(0);
            }
            jobs[i].state = BG;
            if (!background) {
                jobs[i].state = FG;
            } 
            strncpy(jobs[i].cmdline, cmd, MAX_LINE - 1);
            jobs[i].cmdline[MAX_LINE - 1] = '\0';
            return;
        }
    }

    fprintf(stderr, "jobs: job table full, not tracking pid %d\n", pid);
}

// prints current jobs array with jid, pid, state and commmand
void listjobs() {
    int count = 0;
    for (int i = 0; i < MAX_JOBS; i++) {
        if (jobs[i].pid != 0) {
            count++;
            const char *state = "Unknown";

            if (jobs[i].state == BG) {
                state = "Running";
            } else if (jobs[i].state == FG) {
                state = "Foreground";
            } else if (jobs[i].state == ST) {
                state = "Stopped";
            }

            printf("Job ID: [%d] Process ID: (%d) State: %s Command: %s\n", jobs[i].jid, jobs[i].pid, state, jobs[i].cmdline);
        }
    }
    if (count == 0) {
        printf("No jobs active\n");
    }
}

// builds command string from my_argv
void build_cmd(char** my_argv, char *cmd) {

    size_t i = 0;
    size_t j = 0;       

    while (my_argv[j]) {
        if (j == 0 && sleep_flag) {
            char first[] = "sleep ";
            memcpy(cmd + i, first, sizeof(first) - 1); 
            i += sizeof(first) - 1;
            j++; 
            continue;
        }
        size_t k = 0; 

        while (my_argv[j][k] != '\0') {
            cmd[i] = my_argv[j][k];
            i++;
            k++;
        }
        cmd[i] = ' ';
        i++;
        j++;
    }

    cmd[i] = '\0';

}

// executes input argument array
void execute(char **my_argv) {
    int background = 0;
    pid_t pid;
    sleep_flag = 0;

    // handle builtin commands and null argument
    if (my_argv[0] == NULL) {
        return;
    } else if (builtin_cmd(my_argv)) {
        return;
    }

    // check if command is a background command
    size_t last_idx = 0;
    while (my_argv[last_idx] != NULL) {
        last_idx++;
    }
    if (last_idx > 0 && strcmp(my_argv[last_idx - 1], "&") == 0) {
        background = 1;
        my_argv[last_idx - 1] = NULL;
    }

    // for (int i = 0; my_argv[i]; i++) {
    //     printf("%s\n", my_argv[i]);
    // }
    
    // setup signal masks to control processes and signal interruptions
    sigset_t mask_all, mask_one, prev_mask;

    sigfillset(&mask_all);
    sigemptyset(&mask_one);
    sigaddset(&mask_all, SIGCHLD);

    sigprocmask(SIG_BLOCK, &mask_one, &prev_mask);

    // create child process
    if ((pid = fork()) == 0) {
        setpgid(0, 0);
        sigprocmask(SIG_SETMASK, &prev_mask, NULL);
        execvp(my_argv[0], my_argv);
        perror("execvp");
        exit(1);
    }

    // add job while protecting signals
    sigprocmask(SIG_BLOCK, &mask_all, NULL);
    add_job(pid, my_argv, background);
    sigprocmask(SIG_SETMASK, &prev_mask, NULL);

    // repeat shell loop if background job or wait if foregroud job
    if (background) {        
        printf("[bg] started pid %d jid %d (%s)\n", pid, get_jid(pid), jobs[get_jid(pid) - 1].cmdline);
    } else {
        printf("[fg] started pid %d jid %d (%s)\n", pid, get_jid(pid), jobs[get_jid(pid) - 1].cmdline);
        sigset_t mask;
        sigemptyset(&mask);
        while (pid == get_fgpid(jobs)) {
            sigsuspend(&mask);
        }
        sigprocmask(SIG_SETMASK, &mask, NULL);
    }

}
