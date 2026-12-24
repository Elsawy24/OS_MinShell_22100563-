#include "shell.h"
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(void)
{
    bool interactive = isatty(STDIN_FILENO);
    bool quit = false;
    char *line = NULL;
    size_t capacity = 0;
    int status = 0;

    setvbuf(stdin, NULL, _IONBF, 0);
    setvbuf(stdout, NULL, _IOLBF, 0);
    if (interactive) {
        signal(SIGINT, SIG_IGN);
        signal(SIGQUIT, SIG_IGN);
    }
    while (!quit) {
        if (interactive) {
            fputs("minishell> ", stdout);
            fflush(stdout);
        }
        errno = 0;
        ssize_t n = getline(&line, &capacity, stdin);
        if (n < 0) {
            if (feof(stdin)) {
                if (interactive) putchar('\n');
                break;
            }
            if (errno == EINTR) {
                clearerr(stdin);
                continue;
            }
            perror("minishell: input");
            status = 1;
            break;
        }
        if (line[n - 1] != '\n') {
            if ((size_t)n + 2 > capacity) {
                capacity = (size_t)n + 2;
                line = resize(line, capacity);
            }
            line[n++] = '\n';
            line[n] = '\0';
        }
        Plan plan = {0};
        if (parse_line(&plan, line, (size_t)n) != 0)
            status = 2;
        else if (plan.count || plan.name)
            status = execute(&plan, &quit);
        free_plan(&plan);
    }
    free(line);
    return status;
}
