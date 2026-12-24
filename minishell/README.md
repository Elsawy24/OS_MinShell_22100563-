# Mini Shell | CSE233 Operating Systems, Assignment 3

Abdelrahman Mohamed Elsawy · 22100563

This C11 shell reads a line, uses Flex and Bison to build a plan, and runs it
through POSIX system calls. It supports one foreground command or a pair
connected by a pipe.

## Build and run

On Ubuntu, Debian or Windows with Ubuntu in WSL, open a Linux terminal.
Install the build tools if needed.

```sh
sudo apt update
sudo apt install build-essential flex bison
```

After extracting the archive, open the directory containing this README
and the Makefile. Run the following commands there.

```sh
make
./minishell
```

Enter these commands one line at a time at the `minishell> ` prompt.
Use a fresh working directory if files named colors or upper already exist.

```sh
pwd
COURSE=CSE233
echo "Welcome to $COURSE"
echo red > colors
echo blue >> colors
cat < colors | tr a-z A-Z > upper
cat upper
cd /tmp
pwd
exit
```

The first `pwd` prints your starting directory. The greeting includes CSE233.
The file upper contains RED and BLUE on separate lines. The second `pwd`
prints /tmp. Ctrl-D at an empty prompt also ends the session. When reading
from a file or pipe, the shell omits prompts. For example, run this from
the Linux terminal after exiting minishell.

```sh
printf 'echo first\necho second\n' | ./minishell
```

## Features and scope

- Whitespace-only lines and comments at token boundaries are ignored.
  The last line of a script runs even when it has no trailing newline.
- External commands use fork and execvp. A bare name uses PATH. A name
  containing a slash selects a path directly. The parent waits for its children.
- Standalone cd, pwd and exit run in the parent. cd requires one directory
  and updates PWD. Missing and invalid directories produce a diagnostic.
  pwd and exit take no arguments. Pipeline built-ins act in their child only.
- The shell inherits its environment. $NAME expands inside unquoted and
  double-quoted text. Undefined variables produce an empty string. Single
  quotes preserve literal text. A value stays in one argument, including spaces.
- Extra features include standalone NAME=value, NAME= to store an empty
  string, simple quotes, comments, built-in redirection and pipeline built-ins.
  Use no spaces around the assignment sign. Quote values containing spaces.
- Each stage accepts one input file (<) and one output file (> or >>).
  Output truncates with > and appends with >>. Both can create a file.
  Input is opened first. A file overrides the corresponding pipe connection.
- Errors go to stderr. A malformed line never reaches execution. At EOF
  the shell returns the last status, initially 0. Explicit exit returns 0.
  Syntax errors return 2, redirection failures 1, missing executables 127,
  and other exec failures 126. Pipelines report the right stage's status.
- Limits include one pipe, foreground execution only, and one command line
  at a time. Flex recognizes & and the parser reports it as unsupported.
  There is no job control, wildcard expansion, command substitution,
  semicolon sequencing, backslash escaping, multiline quoting, field
  splitting, brace expansion or redirect of stderr. A program such as
  printf can still interpret backslashes in its own arguments.

## Clean up

Run `make clean` from the Linux terminal to remove the executable, object
files and generated Flex and Bison files. Run `make` again to rebuild.

## File guide

| File | Role |
| --- | --- |
| main.c | Prompt, line input, EOF, status and cleanup |
| shell.l | Flex rules, token values and per-line scanner buffers |
| shell.y | Bison grammar, syntax diagnostics and plan construction |
| shell.h | Shared command structures and public function declarations |
| command.c | Argument storage, variable expansion and plan cleanup |
| builtins.c | cd, pwd and exit |
| executor.c | Redirection, fork, execvp, pipes and waitpid |
| Makefile | Build and clean targets |
| screenshots/code/ | Numbered screenshots covering the source files and Makefile |
| screenshots/run/ | Build, commands, variables, redirection, pipes and error recovery |
| theory_answers.pdf | Theory questions derived from the assignment objectives and rubric, with worked examples |
