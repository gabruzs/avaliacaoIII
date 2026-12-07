#ifndef RUNTIME_H
#define RUNTIME_H

#include <stdbool.h>
#include <stddef.h>

typedef struct Expr Expr;
typedef struct Variable Variable;
typedef struct PrintArgument PrintArgument;

typedef struct {
    PrintArgument *first;
    PrintArgument *last;
} PrintArgs;

typedef struct {
    Variable *variables;
} Runtime;

typedef enum {
    OP_ADD,
    OP_SUBTRACT,
    OP_MULTIPLY,
    OP_DIVIDE,
    OP_POSITIVE,
    OP_NEGATE,
    OP_GROUP,
    OP_SQRT,
    OP_POW,
    OP_EQUAL,
    OP_NOT_EQUAL,
    OP_LESS,
    OP_LESS_EQUAL,
    OP_GREATER,
    OP_GREATER_EQUAL
} Operation;

void *allocate(size_t size);
char *copy_text(const char *text);

Expr *expr_number(double value, int line);
Expr *expr_text(char *text, int line);
Expr *expr_variable(char *name, int line);
Expr *expr_operation(Operation op, Expr *left, Expr *right, int line);
void expr_destroy(Expr *expr);

PrintArgs print_args_append(PrintArgs args, Expr *expr);
void print_args_destroy(PrintArgs args);

bool runtime_check_condition(const Runtime *runtime, const Expr *condition, bool *execute);
bool runtime_print(const Runtime *runtime, PrintArgs args);
bool runtime_assign(Runtime *runtime, const char *name, const Expr *expr);
void runtime_destroy(Runtime *runtime);

#endif
