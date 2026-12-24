#include "shell.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void *resize(void *ptr, size_t bytes)
{
    void *result = realloc(ptr, bytes);
    if (!result) {
        perror("minishell: memory");
        exit(EXIT_FAILURE);
    }
    return result;
}

void add_argument(Command *cmd, char *word)
{
    if (cmd->argc + 1 >= cmd->capacity) {
        cmd->capacity = cmd->capacity ? cmd->capacity * 2 : 8;
        cmd->argv = resize(cmd->argv, cmd->capacity * sizeof(*cmd->argv));
    }
    cmd->argv[cmd->argc++] = word;
    cmd->argv[cmd->argc] = NULL;
}

void free_plan(Plan *plan)
{
    for (size_t i = 0; i < 2; ++i) {
        Command *cmd = &plan->stages[i];
        for (size_t j = 0; j < cmd->argc; ++j) free(cmd->argv[j]);
        free(cmd->argv);
        free(cmd->input);
        free(cmd->output);
    }
    free(plan->name);
    free(plan->value);
}

static void append(char **out, size_t *used, size_t *cap, const char *s, size_t n)
{
    if (*used + n + 1 > *cap) {
        *cap = 2 * (*used + n + 1);
        *out = resize(*out, *cap);
    }
    memcpy(*out + *used, s, n);
    *used += n;
}

char *expand_word(const char *word)
{
    size_t cap = strlen(word) + 1, used = 0;
    char *out = resize(NULL, cap);
    char quote = 0;
    for (const char *p = word; *p;) {
        if (*p == '\'' || *p == '"') {
            if (!quote) { quote = *p++; continue; }
            if (quote == *p) { quote = 0; ++p; continue; }
        }
        if (*p == '$' && quote != '\'' &&
            (isalpha((unsigned char)p[1]) || p[1] == '_')) {
            const char *start = ++p;
            while (isalnum((unsigned char)*p) || *p == '_') ++p;
            size_t n = (size_t)(p - start);
            char *name = resize(NULL, n + 1);
            memcpy(name, start, n);
            name[n] = '\0';
            const char *value = getenv(name);
            if (value) append(&out, &used, &cap, value, strlen(value));
            free(name);
        } else {
            append(&out, &used, &cap, p++, 1);
        }
    }
    out[used] = '\0';
    return out;
}
