#include "shell.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static char *directory(void)
{
    size_t size = 128;
    char *path = NULL;
    for (;;) {
        path = resize(path, size);
        if (getcwd(path, size)) return path;
        if (errno != ERANGE) {
            perror("minishell: getcwd");
            free(path);
            return NULL;
        }
        size *= 2;
    }
}

bool is_builtin(const Command *cmd)
{
    const char *name = cmd->argv[0];
    return !strcmp(name, "cd") || !strcmp(name, "pwd") || !strcmp(name, "exit");
}

int run_builtin(const Command *cmd, bool *quit)
{
    const char *name = cmd->argv[0];
    if (!strcmp(name, "cd")) {
        if (cmd->argc != 2) {
            fprintf(stderr, "minishell: cd: expected one directory\n");
            return 2;
        }
        if (chdir(cmd->argv[1]) < 0) {
            fprintf(stderr, "minishell: cd: %s: %s\n", cmd->argv[1], strerror(errno));
            return 1;
        }
        char *path = directory();
        if (!path) return 1;
        int result = setenv("PWD", path, 1);
        if (result < 0) perror("minishell: PWD");
        free(path);
        return result < 0;
    }
    if (cmd->argc != 1) {
        fprintf(stderr, "minishell: %s: no arguments expected\n", name);
        return 2;
    }
    if (!strcmp(name, "exit")) {
        *quit = true;
        return 0;
    }
    char *path = directory();
    if (!path) return 1;
    int result = puts(path);
    free(path);
    return result == EOF;
}
