%code requires {
    #include "shell.h"
}
%code {
    #include <stdio.h>
    #include <stdlib.h>
    int yylex(void);
    static void yyerror(Plan *plan, const char *message)
    {
        (void)plan;
        fprintf(stderr, "minishell: %s\n", message);
    }

    static Command *current(Plan *plan)
    {
        return &plan->stages[plan->count - 1];
    }
}
%define parse.error verbose
%parse-param {Plan *plan}
%union { char *text; }
%token <text> WORD "word" NAME "variable name"
%token INPUT "<" OUTPUT ">" APPEND ">>" PIPE "|" EOL "end of line"
%token BACKGROUND "& (background execution unsupported)" EQUAL "="
%token UNMATCHED "unmatched quote" INVALID "invalid character"
%destructor { free($$); } <text>
%%
line:
      EOL
    | NAME EQUAL WORD EOL  { plan->name = $1; plan->value = $3; }
    | NAME EQUAL EOL       { plan->name = $1; plan->value = expand_word(""); }
    | command EOL
    | command PIPE command EOL
    ;

command:
      start items {
          if (!current(plan)->argc) {
              yyerror(plan, "syntax error: missing command");
              YYABORT;
          }
      }
    ;
start: %empty { ++plan->count; };
items: item | items item;
item:
      WORD { add_argument(current(plan), $1); }
    | INPUT WORD {
          if (current(plan)->input) {
              free($2);
              yyerror(plan, "syntax error: duplicate input redirection");
              YYABORT;
          }
          current(plan)->input = $2;
      }
    | output_op WORD {
          if (current(plan)->output) {
              free($2);
              yyerror(plan, "syntax error: duplicate output redirection");
              YYABORT;
          }
          current(plan)->output = $2;
      }
    ;
output_op:
      OUTPUT { current(plan)->append = false; }
    | APPEND { current(plan)->append = true; }
    ;
%%
