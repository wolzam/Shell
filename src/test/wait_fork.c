#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>

// function that mimics a process with several child processes, in this case input amount of separate processes
int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <n>\n", argv[0]);
        exit(0);
    }
    int i = 0;
    int processes = atoi(argv[1]);

    if (processes > 9) {
        printf("input too high");
        exit(0);
    }
    
    for (i=1; i < processes; i++) {
        pid_t pid = fork();
        if (pid == 0) {
        } else {
            break;
        }
    }

    sleep(10);

    exit(0);
}