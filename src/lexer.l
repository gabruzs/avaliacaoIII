%option noyywrap nounput noinput nodefault

%{
#include <errno.h>
#include <stdlib.h>

#include "parser.h"

static int line_number = 1;
static bool line_has_token;

#define YY_USER_ACTION yylloc.first_line = yylloc.last_line = line_number;

static int token(int kind)
{
    line_has_token = true;
    return kind;
}
%}

DIGIT       [0-9]
NUMBER      ({DIGIT}+(\.{DIGIT}*)?|\.{DIGIT}+)([eE][+-]?{DIGIT}+)?
IDENTIFIER  [a-zA-Z_][a-zA-Z_0-9]*

%%

[ \t]+           { /* Espaços horizontais separam tokens. */ }
\r\n|\n|\r       { ++line_number; line_has_token = false; return EOL; }
{NUMBER}         {
                     errno = 0;
                     yylval.number = strtod(yytext, NULL);
                     return token(errno == ERANGE ? INVALID : NUMBER);
                 }
{IDENTIFIER}     { yylval.text = copy_text(yytext); return token(IDENTIFIER); }
[=+*/()-]        { return token(yytext[0]); }
.                { return token(INVALID); }
<<EOF>>          {
                     yylloc.first_line = yylloc.last_line = line_number;
                     if (line_has_token) {
                         line_has_token = false;
                         return EOL;
                     }
                     return 0;
                 }

%%
