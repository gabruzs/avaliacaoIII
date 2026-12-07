%code requires {
    #include "runtime.h"
}

%code {
    #include <stdio.h>
    #include <stdlib.h>

    int yylex(void);
    static void yyerror(Runtime *runtime, const char *message);
}

%define parse.error detailed
%define parse.lac full
%locations
%parse-param { Runtime *runtime }

%union {
    double number;
    char *text;
    Expr *expression;
}

%token <number> NUMBER "número"
%token <text> IDENTIFIER "identificador"
%token EOL "fim de linha"
%token INVALID "token inválido"

%type <expression> expression

%destructor { free($$); } <text>
%destructor { expr_destroy($$); } <expression>

%left '+' '-'
%left '*' '/'
%precedence UNARY

%%

program:
    %empty
  | program EOL
  | program assignment
  ;

assignment:
    IDENTIFIER '=' expression EOL
    {
        bool success = runtime_assign(runtime, $1, $3);
        free($1);
        expr_destroy($3);
        if (!success) {
            YYABORT;
        }
    }
  ;

expression:
    NUMBER                           { $$ = expr_number($1, @1.first_line); }
  | IDENTIFIER                       { $$ = expr_variable($1, @1.first_line); }
  | '(' expression ')'               { $$ = $2; }
  | expression '+' expression        { $$ = expr_operation(OP_ADD, $1, $3, @2.first_line); }
  | expression '-' expression        { $$ = expr_operation(OP_SUBTRACT, $1, $3, @2.first_line); }
  | expression '*' expression        { $$ = expr_operation(OP_MULTIPLY, $1, $3, @2.first_line); }
  | expression '/' expression        { $$ = expr_operation(OP_DIVIDE, $1, $3, @2.first_line); }
  | '+' expression %prec UNARY       { $$ = expr_operation(OP_POSITIVE, $2, NULL, @1.first_line); }
  | '-' expression %prec UNARY       { $$ = expr_operation(OP_NEGATE, $2, NULL, @1.first_line); }
  ;

%%

static void yyerror(Runtime *runtime, const char *message)
{
    (void)runtime;
    fprintf(stderr, "Linha %d: %s\n", yylloc.first_line, message);
}
