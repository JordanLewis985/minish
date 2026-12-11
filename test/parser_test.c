#include "parser.h"

#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void assert_empty_pipeline(const struct pipeline *pipeline)
{
    assert(pipeline->commands == NULL);
    assert(pipeline->command_count == 0);
    assert(!pipeline->background);
}

static void test_blank_input(void)
{
    struct pipeline pipeline;
    assert(parse_line("", &pipeline) == NULL);
    assert_empty_pipeline(&pipeline);
    free_pipeline(&pipeline);

    assert(parse_line(" \t\n", &pipeline) == NULL);
    assert_empty_pipeline(&pipeline);
    free_pipeline(&pipeline);
}

static void test_quoted_and_escaped_arguments(void)
{
    struct pipeline pipeline;
    assert(parse_line("echo \"hello world\" 'a|b' a\\ b \"\" pre'mid'post\n",
                      &pipeline) == NULL);
    assert(pipeline.command_count == 1);
    assert(!pipeline.background);

    const struct command *command = &pipeline.commands[0];
    const char *expected[] = {"echo", "hello world", "a|b", "a b", "", "premidpost"};
    assert(command->argc == sizeof expected / sizeof *expected);
    for (size_t i = 0; i < command->argc; ++i) {
        assert(strcmp(command->argv[i], expected[i]) == 0);
    }
    assert(command->argv[command->argc] == NULL);
    assert(command->redirection_count == 0);
    free_pipeline(&pipeline);
    assert_empty_pipeline(&pipeline);
}

static void assert_redirection(const struct redirection *redirection,
                               enum redirect_kind kind, const char *path)
{
    assert(redirection->kind == kind);
    assert(strcmp(redirection->path, path) == 0);
}

static void test_background_pipeline_with_redirections(void)
{
    struct pipeline pipeline;
    assert(parse_line("<\"input file\" cat|wc -l>out>>log&\n", &pipeline) == NULL);
    assert(pipeline.command_count == 2);
    assert(pipeline.background);

    const struct command *cat = &pipeline.commands[0];
    assert(cat->argc == 1);
    assert(strcmp(cat->argv[0], "cat") == 0);
    assert(cat->argv[1] == NULL);
    assert(cat->redirection_count == 1);
    assert_redirection(&cat->redirections[0], REDIRECT_INPUT, "input file");

    const struct command *wc = &pipeline.commands[1];
    assert(wc->argc == 2);
    assert(strcmp(wc->argv[0], "wc") == 0);
    assert(strcmp(wc->argv[1], "-l") == 0);
    assert(wc->argv[2] == NULL);
    assert(wc->redirection_count == 2);
    assert_redirection(&wc->redirections[0], REDIRECT_OUTPUT, "out");
    assert_redirection(&wc->redirections[1], REDIRECT_APPEND, "log");
    free_pipeline(&pipeline);
}

static void test_array_growth(void)
{
    struct pipeline pipeline;
    assert(parse_line("echo a b c d >one >two >three >four >five | a | b | c | d",
                      &pipeline) == NULL);
    assert(pipeline.command_count == 5);
    assert(!pipeline.background);
    const struct command *first = &pipeline.commands[0];
    assert(first->argc == 5 && first->argv[5] == NULL);
    assert(strcmp(first->argv[4], "d") == 0);
    assert(first->redirection_count == 5);
    assert_redirection(&first->redirections[4], REDIRECT_OUTPUT, "five");
    assert(strcmp(pipeline.commands[4].argv[0], "d") == 0);
    free_pipeline(&pipeline);
}

static void test_invalid_input(void)
{
    const char *inputs[] = {
        "| wc",
        "cat < input |",
        "cat || wc",
        "cat >",
        "cat > | wc",
        "cat & wc",
        "cat 'unfinished",
        "cat \"unfinished",
        "cat \\",
        "> output"
    };

    for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
        struct pipeline pipeline;
        if (parse_line(inputs[i], &pipeline) == NULL) {
            fprintf(stderr, "parser accepted invalid input: %s\n", inputs[i]);
            free_pipeline(&pipeline);
            assert(0);
        }
        assert_empty_pipeline(&pipeline);
        free_pipeline(&pipeline);
    }
}

int main(void)
{
    test_blank_input();
    test_quoted_and_escaped_arguments();
    test_background_pipeline_with_redirections();
    test_array_growth();
    test_invalid_input();
    puts("Parser tests passed");
    return 0;
}
