CC ?= cc
CPPFLAGS += -D_POSIX_C_SOURCE=200809L
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2
OBJECTS = main.o command.o builtins.o executor.o shell.tab.o lex.yy.o

.PHONY: all clean
all: minishell

minishell: $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $(OBJECTS) $(LDLIBS)

$(OBJECTS): shell.h
shell.tab.c: shell.y
	bison -Wall -d -o shell.tab.c shell.y

shell.tab.h: shell.tab.c
	@[ -f $@ ] || bison -Wall -d -o shell.tab.c shell.y

lex.yy.c: shell.l shell.tab.h
	flex -o $@ shell.l

clean:
	rm -f minishell $(OBJECTS) shell.tab.c shell.tab.h lex.yy.c
