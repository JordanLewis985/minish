#include "parser.h"

#include <ctype.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static const char out_of_memory[] = "out of memory";

static void skip_space(const char **cursor)
{
    while (isspace((unsigned char)**cursor)) {
        ++*cursor;
    }
}

static bool is_word_char(char ch)
{
    return ch != '\0' && !isspace((unsigned char)ch) &&
           strchr("|&<>", ch) == NULL;
}

static void *grow_array(void *items, size_t *capacity, size_t size)
{
    if (*capacity > SIZE_MAX / size / 2) {
        return NULL;
    }

    size_t next = *capacity == 0 ? 4 : *capacity * 2;
    void *grown = realloc(items, next * size);
    if (grown != NULL) {
        *capacity = next;
    }
    return grown;
}

static const char *read_word(const char **cursor, char *scratch, char **word)
{
    const char *input = *cursor;
    char *output = scratch;
    char quote = '\0';

    while (quote != '\0' ? *input != '\0' : is_word_char(*input)) {
        char ch = *input++;
        if (quote != '\0' && ch == quote) {
            quote = '\0';
        } else if (quote == '\0' && (ch == '\'' || ch == '"')) {
            quote = ch;
        } else if (ch == '\\' && quote != '\'' &&
                   (quote == '\0' || (*input != '\0' &&
                                       strchr("\"\\$`\n", *input) != NULL))) {
            if (*input == '\0' || *input == '\n') {
                return "expected a character after backslash";
            }
            *output++ = *input++;
        } else {
            *output++ = ch;
        }
    }

    if (quote != '\0') {
        return "unterminated quote";
    }

    *output = '\0';
    size_t size = (size_t)(output - scratch) + 1;
    *word = malloc(size);
    if (*word == NULL) {
        return out_of_memory;
    }
    memcpy(*word, scratch, size);
    *cursor = input;
    return NULL;
}

static enum redirect_kind read_redirect(const char **cursor)
{
    if (*(*cursor)++ == '<') {
        return REDIRECT_INPUT;
    }
    if (**cursor == '>') {
        ++*cursor;
        return REDIRECT_APPEND;
    }
    return REDIRECT_OUTPUT;
}

static const char *parse_command(const char **cursor, char *scratch,
                                 struct command *command)
{
    size_t argv_capacity = 0;
    size_t redirect_capacity = 0;

    while (**cursor != '\0' && **cursor != '|' && **cursor != '&') {
        const char *error;
        if (**cursor == '<' || **cursor == '>') {
            enum redirect_kind kind = read_redirect(cursor);
            skip_space(cursor);
            if (!is_word_char(**cursor)) {
                return "expected a redirection path";
            }
            if (command->redirection_count == redirect_capacity) {
                struct redirection *grown = grow_array(
                    command->redirections, &redirect_capacity, sizeof(*grown));
                if (grown == NULL) {
                    return out_of_memory;
                }
                command->redirections = grown;
            }
            char *path;
            error = read_word(cursor, scratch, &path);
            if (error == NULL) {
                command->redirections[command->redirection_count++] =
                    (struct redirection){kind, path};
            }
        } else {
            if (command->argc + 1 >= argv_capacity) {
                char **grown = grow_array(command->argv, &argv_capacity,
                                          sizeof(*grown));
                if (grown == NULL) {
                    return out_of_memory;
                }
                command->argv = grown;
            }
            char *argument;
            error = read_word(cursor, scratch, &argument);
            if (error == NULL) {
                command->argv[command->argc++] = argument;
                command->argv[command->argc] = NULL;
            }
        }
        if (error != NULL) {
            return error;
        }
        skip_space(cursor);
    }

    return command->argc == 0 ? "expected a command" : NULL;
}

void free_pipeline(struct pipeline *pipeline)
{
    for (size_t i = 0; i < pipeline->command_count; ++i) {
        struct command *command = &pipeline->commands[i];
        for (size_t j = 0; j < command->argc; ++j) {
            free(command->argv[j]);
        }
        for (size_t j = 0; j < command->redirection_count; ++j) {
            free(command->redirections[j].path);
        }
        free(command->argv);
        free(command->redirections);
    }
    free(pipeline->commands);
    *pipeline = (struct pipeline){0};
}

const char *parse_line(const char *line, struct pipeline *result)
{
    *result = (struct pipeline){0};
    skip_space(&line);
    if (*line == '\0') {
        return NULL;
    }

    char *scratch = malloc(strlen(line) + 1);
    if (scratch == NULL) {
        return out_of_memory;
    }

    size_t capacity = 0;
    const char *error = NULL;
    for (;;) {
        if (result->command_count == capacity) {
            struct command *grown = grow_array(result->commands, &capacity,
                                               sizeof(*grown));
            if (grown == NULL) {
                error = out_of_memory;
                break;
            }
            result->commands = grown;
        }
        struct command *command = &result->commands[result->command_count++];
        *command = (struct command){0};
        error = parse_command(&line, scratch, command);
        if (error != NULL || *line != '|') {
            break;
        }
        ++line;
        skip_space(&line);
    }

    if (error == NULL && *line == '&') {
        result->background = true;
        ++line;
        skip_space(&line);
        if (*line != '\0') {
            error = "expected end of line after '&'";
        }
    }

    free(scratch);
    if (error != NULL) {
        free_pipeline(result);
    }
    return error;
}
