#include "shell.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int redirect_file(const char *path, int target, int flags)
{
    int fd = open(path, flags, 0666);
    if (fd < 0) {
        fprintf(stderr, "minishell: %s: %s\n", path, strerror(errno));
        return -1;
    }
    if (fd == target) return 0;
    int result = dup2(fd, target);
    if (result < 0) perror("minishell: dup2");
    close(fd);
    return result < 0 ? -1 : 0;
}

static int redirect(const Command *cmd)
{
    if (cmd->input && redirect_file(cmd->input, STDIN_FILENO, O_RDONLY) < 0)
        return -1;
    int flags = O_WRONLY | O_CREAT | (cmd->append ? O_APPEND : O_TRUNC);
    if (cmd->output && redirect_file(cmd->output, STDOUT_FILENO, flags) < 0)
        return -1;
    return 0;
}

static int parent_builtin(const Command *cmd, bool *quit)
{
    if (!cmd->input && !cmd->output) return run_builtin(cmd, quit);
    fflush(stdout);
    int in = dup(STDIN_FILENO);
    if (in < 0) { perror("minishell: dup"); return 1; }
    int out = dup(STDOUT_FILENO);
    if (out < 0) {
        perror("minishell: dup");
        close(in);
        return 1;
    }
    int status = redirect(cmd) < 0 ? 1 : run_builtin(cmd, quit);
    if (fflush(stdout) == EOF) {
        perror("minishell: write");
        clearerr(stdout);
        status = 1;
    }
    int restored = dup2(in, STDIN_FILENO);
    if (dup2(out, STDOUT_FILENO) < 0 || restored < 0) {
        fprintf(stderr, "minishell: failed to restore standard streams\n");
        *quit = true;
        status = 1;
    }
    close(in);
    close(out);
    return status;
}

static void close_pipe(int ends[2])
{
    close(ends[0]);
    close(ends[1]);
}

static void child(const Command *cmd, int *ends, size_t index)
{
    signal(SIGINT, SIG_DFL);
    signal(SIGQUIT, SIG_DFL);
    signal(SIGPIPE, SIG_DFL);
    if (ends) {
        int source = index == 0 ? ends[1] : ends[0];
        int target = index == 0 ? STDOUT_FILENO : STDIN_FILENO;
        if (dup2(source, target) < 0) {
            perror("minishell: pipe dup2");
            _exit(1);
        }
        close_pipe(ends);
    }
    if (redirect(cmd) < 0) _exit(1);
    if (is_builtin(cmd)) {
        bool local_quit = false;
        int code = run_builtin(cmd, &local_quit);
        if (fflush(stdout) == EOF) code = 1;
        _exit(code);
    }
    if (!cmd->argv[0][0]) {
        fprintf(stderr, "minishell: empty command name\n");
        _exit(127);
    }
    execvp(cmd->argv[0], cmd->argv);
    int error = errno;
    fprintf(stderr, "minishell: %s: %s\n", cmd->argv[0], strerror(error));
    _exit(error == ENOENT ? 127 : 126);
}

static int collect(pid_t pid)
{
    int status;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno == EINTR) continue;
        perror("minishell: waitpid");
        return 1;
    }
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
    return 1;
}

int execute(const Plan *plan, bool *quit)
{
    if (plan->name) {
        if (setenv(plan->name, plan->value, 1) < 0) {
            perror("minishell: setenv");
            return 1;
        }
        return 0;
    }
    if (plan->count == 1 && is_builtin(&plan->stages[0]))
        return parent_builtin(&plan->stages[0], quit);

    int ends[2];
    bool paired = plan->count == 2;
    if (paired && pipe(ends) < 0) {
        perror("minishell: pipe");
        return 1;
    }
    fflush(NULL);
    pid_t pids[2];
    for (size_t i = 0; i < plan->count; ++i) {
        pids[i] = fork();
        if (pids[i] == 0) child(&plan->stages[i], paired ? ends : NULL, i);
        if (pids[i] < 0) {
            perror("minishell: fork");
            if (paired) close_pipe(ends);
            if (i == 1) {
                kill(pids[0], SIGKILL);
                collect(pids[0]);
            }
            return 1;
        }
    }
    if (paired) close_pipe(ends);
    int status = collect(pids[0]);
    if (paired) status = collect(pids[1]);
    return status;
}
