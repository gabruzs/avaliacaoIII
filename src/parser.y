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
    PrintArgs arguments;
}

%token <number> NUMBER "número"
%token <text> IDENTIFIER "identificador"
%token <text> STRING "texto"
%token IF "if"
%token PRINT "print"
%token SQRT "sqrt"
%token POW "pow"
%token EOL "fim de linha"
%token INVALID_CHARACTER "caractere inválido"
%token INVALID_STRING "texto inválido (aspas ou escape)"
%token NUMBER_RANGE "número fora da faixa"

%token EQUAL "=="
%token NOT_EQUAL "!="
%token LESS_EQUAL "<="
%token GREATER_EQUAL ">="

%type <expression> expression print_argument optional_condition
%type <arguments> print_arguments

%destructor { free($$); } <text>
%destructor { expr_destroy($$); } <expression>
%destructor { print_args_destroy($$); } <arguments>

%nonassoc EQUAL NOT_EQUAL '<' LESS_EQUAL '>' GREATER_EQUAL
%left '+' '-'
%left '*' '/'
%precedence UNARY

%%

program:
    %empty
  | program EOL
  | program statement
  ;

statement:
    optional_condition IDENTIFIER '=' expression EOL
    {
        bool execute;
        bool success = runtime_check_condition(runtime, $1, &execute)
                    && (!execute || runtime_assign(runtime, $2, $4));
        expr_destroy($1);
        free($2);
        expr_destroy($4);
        if (!success) {
            YYABORT;
        }
    }
  | optional_condition PRINT print_arguments EOL
    {
        bool execute;
        bool success = runtime_check_condition(runtime, $1, &execute)
                    && (!execute || runtime_print(runtime, $3));
        expr_destroy($1);
        print_args_destroy($3);
        if (!success) {
            YYABORT;
        }
    }
  ;

optional_condition:
    %empty                 { $$ = NULL; }
  | IF expression EOL      { $$ = $2; }
  ;

print_arguments:
    print_argument                      { $$ = print_args_append((PrintArgs){0}, $1); }
  | print_arguments ',' print_argument  { $$ = print_args_append($1, $3); }
  ;

print_argument:
    expression                        { $$ = $1; }
  | STRING                            { $$ = expr_text($1, @1.first_line); }
  ;

expression:
    NUMBER                           { $$ = expr_number($1, @1.first_line); }
  | IDENTIFIER                       { $$ = expr_variable($1, @1.first_line); }
  | '(' expression ')'               { $$ = expr_operation(OP_GROUP, $2, NULL, @1.first_line); }
  | SQRT '(' expression ')'          { $$ = expr_operation(OP_SQRT, $3, NULL, @1.first_line); }
  | POW '(' expression ',' expression ')'
                                      { $$ = expr_operation(OP_POW, $3, $5, @1.first_line); }
  | expression '+' expression        { $$ = expr_operation(OP_ADD, $1, $3, @2.first_line); }
  | expression '-' expression        { $$ = expr_operation(OP_SUBTRACT, $1, $3, @2.first_line); }
  | expression '*' expression        { $$ = expr_operation(OP_MULTIPLY, $1, $3, @2.first_line); }
  | expression '/' expression        { $$ = expr_operation(OP_DIVIDE, $1, $3, @2.first_line); }
  | expression EQUAL expression      { $$ = expr_operation(OP_EQUAL, $1, $3, @2.first_line); }
  | expression NOT_EQUAL expression  { $$ = expr_operation(OP_NOT_EQUAL, $1, $3, @2.first_line); }
  | expression '<' expression        { $$ = expr_operation(OP_LESS, $1, $3, @2.first_line); }
  | expression LESS_EQUAL expression { $$ = expr_operation(OP_LESS_EQUAL, $1, $3, @2.first_line); }
  | expression '>' expression        { $$ = expr_operation(OP_GREATER, $1, $3, @2.first_line); }
  | expression GREATER_EQUAL expression
                                      { $$ = expr_operation(OP_GREATER_EQUAL, $1, $3, @2.first_line); }
  | '+' expression %prec UNARY       { $$ = expr_operation(OP_POSITIVE, $2, NULL, @1.first_line); }
  | '-' expression %prec UNARY       { $$ = expr_operation(OP_NEGATE, $2, NULL, @1.first_line); }
  ;

%%

static void yyerror(Runtime *runtime, const char *message)
{
    (void)runtime;
    fprintf(stderr, "Linha %d: %s\n", yylloc.first_line, message);
}
