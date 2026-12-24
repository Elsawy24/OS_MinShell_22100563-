#ifndef SHELL_H
#define SHELL_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    char **argv;
    size_t argc, capacity;
    char *input, *output;
    bool append;
} Command;

typedef struct {
    Command stages[2];
    size_t count;
    char *name, *value;
} Plan;

void *resize(void *ptr, size_t bytes);
char *expand_word(const char *word);
void add_argument(Command *cmd, char *word);
void free_plan(Plan *plan);
int parse_line(Plan *plan, const char *line, size_t length);
bool is_builtin(const Command *cmd);
int run_builtin(const Command *cmd, bool *quit);
int execute(const Plan *plan, bool *quit);

#endif
