#ifndef MINISH_PARSER_H
#define MINISH_PARSER_H

#include <stdbool.h>
#include <stddef.h>

enum redirect_kind {
    REDIRECT_INPUT,
    REDIRECT_OUTPUT,
    REDIRECT_APPEND
};

struct redirection {
    enum redirect_kind kind;
    char *path;
};

struct command {
    char **argv; /* NULL-terminated for execvp(). */
    size_t argc;
    struct redirection *redirections; /* In source order. */
    size_t redirection_count;
};

struct pipeline {
    struct command *commands;
    size_t command_count;
    bool background;
};

/*
 * Parse one input line. Returns NULL on success or a static error message.
 * Blank input succeeds with zero commands. On error, result is empty.
 * Use free_pipeline() to release a successful result before reusing it.
 */
const char *parse_line(const char *line, struct pipeline *result);
void free_pipeline(struct pipeline *pipeline);

#endif
