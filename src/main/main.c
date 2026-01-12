#include <main.h>
#include <builtins.h>

int main () {

    // command variables;
    char cmdline[MAX_LINE];
    // char cwd[PATH_MAX];
    char *my_argv[MAX_ARGS];

    // redirect stderr to stdout
    dup2(1, 2);

    setup_signals();

    // prompt user
    while (1) {

        printf("my_shell> "); 

        if (fgets(cmdline, sizeof(cmdline), stdin) == NULL) {
            printf("\n");
            break;
        }  
        
        parse(cmdline, my_argv);
        execute(my_argv);       
        fflush(stdout);
    }

    return 0;
}
