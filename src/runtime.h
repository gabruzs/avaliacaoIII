#ifndef RUNTIME_H
#define RUNTIME_H

#include <stdbool.h>
#include <stddef.h>

typedef struct Expr Expr;
typedef struct Variable Variable;

typedef struct {
    Variable *variables;
} Runtime;

typedef enum {
    OP_ADD,
    OP_SUBTRACT,
    OP_MULTIPLY,
    OP_DIVIDE,
    OP_POSITIVE,
    OP_NEGATE
} Operation;

void *allocate(size_t size);
char *copy_text(const char *text);

Expr *expr_number(double value, int line);
Expr *expr_variable(char *name, int line);
Expr *expr_operation(Operation op, Expr *left, Expr *right, int line);
void expr_destroy(Expr *expr);

bool runtime_assign(Runtime *runtime, const char *name, const Expr *expr);
void runtime_destroy(Runtime *runtime);

#endif
