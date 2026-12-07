%option noyywrap nounput noinput nodefault

%{
#include <errno.h>
#include <math.h>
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

static char *read_string(void)
{
    char *text = allocate(yyleng - 1);
    char *output = text;
    for (int index = 1; index < yyleng - 1; ++index) {
        char character = yytext[index];
        if (character == '\\') {
            character = yytext[++index];
            switch (character) {
            case 'n': character = '\n'; break;
            case 'r': character = '\r'; break;
            case 't': character = '\t'; break;
            }
        }
        *output++ = character;
    }
    *output = '\0';
    return text;
}
%}

DIGIT       [0-9]
NUMBER      ({DIGIT}+(\.{DIGIT}*)?|\.{DIGIT}+)([eE][+-]?{DIGIT}+)?
IDENTIFIER  [a-zA-Z_][a-zA-Z_0-9]*

STRING      \"([^\"\\\r\n\x00]|\\[\"\\nrt])*\"
BAD_STRING  \"([^\"\\\r\n\x00]|\\[^\r\n\x00])*\\?\"?

%%

[ \t]+           { /* Espaços horizontais separam tokens. */ }
\r\n|\n|\r       { ++line_number; line_has_token = false; return EOL; }
{NUMBER}         {
                     errno = 0;
                     yylval.number = strtod(yytext, NULL);
                     if (!isfinite(yylval.number) || (errno == ERANGE && yylval.number == 0.0)) {
                         return token(NUMBER_RANGE);
                     }
                     return token(NUMBER);
                 }
"if"             { return token(IF); }
"print"          { return token(PRINT); }
"sqrt"           { return token(SQRT); }
"pow"            { return token(POW); }
{STRING}         { yylval.text = read_string(); return token(STRING); }
{BAD_STRING}     { return token(INVALID_STRING); }
{IDENTIFIER}     { yylval.text = copy_text(yytext); return token(IDENTIFIER); }
"=="             { return token(EQUAL); }
"!="             { return token(NOT_EQUAL); }
"<="             { return token(LESS_EQUAL); }
">="             { return token(GREATER_EQUAL); }
[=+*/(),<>-]     { return token(yytext[0]); }
.                { return token(INVALID_CHARACTER); }
<<EOF>>          {
                     yylloc.first_line = yylloc.last_line = line_number;
                     if (line_has_token) {
                         line_has_token = false;
                         return EOL;
                     }
                     return 0;
                 }

%%
