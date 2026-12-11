#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "parser.h"

int main(void)
{
    char *line = NULL;
    size_t capacity = 0;
    int interactive = isatty(STDIN_FILENO);
    int status = EXIT_SUCCESS;

    for (;;) {
        if (interactive) {
            fputs("minish$ ", stdout);
            fflush(stdout);
        }

        if (getline(&line, &capacity, stdin) == -1) {
            if (ferror(stdin)) {
                perror("minish: reading input");
                status = EXIT_FAILURE;
            }
            break;
        }

        struct pipeline pipeline;
        const char *error = parse_line(line, &pipeline);
        if (error != NULL) {
            fprintf(stderr, "minish: %s\n", error);
            continue;
        }

        fputs(line, stdout);
        free_pipeline(&pipeline);
    }

    free(line);
    return status;
}
