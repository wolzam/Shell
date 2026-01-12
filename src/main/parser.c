#include <parser.h>

void parse(char *line, char **my_argv) {
    int my_argc = 0;

    char *start = line;
    char *end;

    // leading spaces
    while (*start && isspace((unsigned char)*start)) {
        start++;
    }

    // empty string
    if (*start == '\0') {
        line[0] = '\0';
    }

    // trailing spaces
    end = start + strlen(start) - 1;
    while (end > start && isspace((unsigned char)*end)) {
        end--;
    }

    // null terminate string
    *(end + 1) = '\0';

    // convert to arguments
    while (*line != '\0') {

        if (*line == '\0') {
            break;
        }

        // add current argument to my_argv
        my_argv[my_argc++] = line;

        // null terminate current argument
        while (*line && *line != ' ') {
            line++;
        }
        if (*line != '\0') {
            *line = '\0';
            line++;
        }
    }

    // null terminate my_argv
    my_argv[my_argc] = NULL;
}