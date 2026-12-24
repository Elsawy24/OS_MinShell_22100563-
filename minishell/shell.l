%option noyywrap nounput noinput nodefault never-interactive
%{
#include "shell.h"
#include "shell.tab.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>
%}
%s ARGS
NAME    [A-Za-z_][A-Za-z0-9_]*
SQ      \047[^\047\n\x00]*\047
DQ      \"[^\"\n\x00]*\"
PLAIN   [^ \t\r\n\v\f|<>&=\047\"\x00]
PART    ({PLAIN}|{SQ}|{DQ})
%%
[ \t\r\v\f]+            { }
#[^\n]*                 { }
\n                      { BEGIN(INITIAL); return EOL; }
"|"                     { BEGIN(INITIAL); return PIPE; }
"<"                     { BEGIN(ARGS); return INPUT; }
">>"                    { BEGIN(ARGS); return APPEND; }
">"                     { BEGIN(ARGS); return OUTPUT; }
"&"                     { return BACKGROUND; }
<INITIAL>{NAME}/"="     { yylval.text = expand_word(yytext); return NAME; }
<INITIAL>"="            { BEGIN(ARGS); return EQUAL; }
<INITIAL>{PART}+        { BEGIN(ARGS); yylval.text = expand_word(yytext); return WORD; }
<ARGS>({PART}|"=")+     { yylval.text = expand_word(yytext); return WORD; }
[\047\"]                { return UNMATCHED; }
.                       { return INVALID; }
%%
int parse_line(Plan *plan, const char *line, size_t length)
{
    if (length > INT_MAX - 2 || memchr(line, '\0', length)) {
        fprintf(stderr, "minishell: invalid line (too long or contains NUL)\n");
        return 1;
    }
    BEGIN(INITIAL);
    YY_BUFFER_STATE buf = yy_scan_bytes(line, (int)length);
    int result = yyparse(plan);
    yy_delete_buffer(buf);
    yylex_destroy();
    return result;
}
