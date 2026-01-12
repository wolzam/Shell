#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>

// delays for input amount of seconds, mimics sleep
int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <n>\n", argv[0]);
        exit(0);
    }
    int i = 0;
    int time = atoi(argv[1]);

    for (i=0; i < time; i++) {
        sleep(1);
    }
    exit(0);
}
