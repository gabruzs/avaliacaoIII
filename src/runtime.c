#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    EXPR_NUMBER,
    EXPR_VARIABLE,
    EXPR_OPERATION
} ExprKind;

struct Expr {
    ExprKind kind;
    int line;
    union {
        double number;
        char *name;
        struct {
            Operation kind;
            Expr *left;
            Expr *right;
        } operation;
    } value;
};

struct Variable {
    char *name;
    double value;
    Variable *next;
};

void *allocate(size_t size)
{
    void *memory = malloc(size);
    if (!memory) {
        fputs("Erro: memória insuficiente.\n", stderr);
        exit(EXIT_FAILURE);
    }
    return memory;
}

char *copy_text(const char *text)
{
    size_t size = strlen(text) + 1;
    char *copy = allocate(size);
    return memcpy(copy, text, size);
}

Expr *expr_number(double value, int line)
{
    Expr *expr = allocate(sizeof *expr);
    *expr = (Expr){.kind = EXPR_NUMBER, .line = line, .value.number = value};
    return expr;
}

Expr *expr_variable(char *name, int line)
{
    Expr *expr = allocate(sizeof *expr);
    *expr = (Expr){.kind = EXPR_VARIABLE, .line = line, .value.name = name};
    return expr;
}

Expr *expr_operation(Operation op, Expr *left, Expr *right, int line)
{
    Expr *expr = allocate(sizeof *expr);
    *expr = (Expr){
        .kind = EXPR_OPERATION, .line = line,
        .value.operation = {.kind = op, .left = left, .right = right}
    };
    return expr;
}

void expr_destroy(Expr *expr)
{
    if (!expr) {
        return;
    }
    if (expr->kind == EXPR_VARIABLE) {
        free(expr->value.name);
    } else if (expr->kind == EXPR_OPERATION) {
        expr_destroy(expr->value.operation.left);
        expr_destroy(expr->value.operation.right);
    }
    free(expr);
}

static Variable *find_variable(const Runtime *runtime, const char *name)
{
    for (Variable *variable = runtime->variables; variable; variable = variable->next) {
        if (strcmp(variable->name, name) == 0) {
            return variable;
        }
    }
    return NULL;
}

static bool evaluate(const Runtime *runtime, const Expr *expr, double *result);

static bool evaluate_operation(const Runtime *runtime, const Expr *expr, double *result)
{
    double left;
    double right = 0;
    if (!evaluate(runtime, expr->value.operation.left, &left)) {
        return false;
    }
    const Expr *right_expr = expr->value.operation.right;
    if (right_expr && !evaluate(runtime, right_expr, &right)) {
        return false;
    }

    switch (expr->value.operation.kind) {
    case OP_ADD:
        *result = left + right;
        return true;
    case OP_SUBTRACT:
        *result = left - right;
        return true;
    case OP_MULTIPLY:
        *result = left * right;
        return true;
    case OP_DIVIDE:
        if (right == 0) {
            fprintf(stderr, "Linha %d: divisão por zero.\n", expr->line);
            return false;
        }
        *result = left / right;
        return true;
    case OP_POSITIVE:
        *result = left;
        return true;
    case OP_NEGATE:
        *result = -left;
        return true;
    }
    return false;
}

static bool evaluate(const Runtime *runtime, const Expr *expr, double *result)
{
    switch (expr->kind) {
    case EXPR_NUMBER:
        *result = expr->value.number;
        return true;
    case EXPR_VARIABLE: {
        const Variable *variable = find_variable(runtime, expr->value.name);
        if (!variable) {
            fprintf(stderr, "Linha %d: variável '%s' não definida.\n",
                    expr->line, expr->value.name);
            return false;
        }
        *result = variable->value;
        return true;
    }
    case EXPR_OPERATION:
        return evaluate_operation(runtime, expr, result);
    }
    return false;
}

bool runtime_assign(Runtime *runtime, const char *name, const Expr *expr)
{
    double value;
    if (!evaluate(runtime, expr, &value)) {
        return false;
    }

    Variable *variable = find_variable(runtime, name);
    if (!variable) {
        variable = allocate(sizeof *variable);
        *variable = (Variable){.name = copy_text(name), .next = runtime->variables};
        runtime->variables = variable;
    }
    variable->value = value;
    return true;
}

void runtime_destroy(Runtime *runtime)
{
    while (runtime->variables) {
        Variable *variable = runtime->variables;
        runtime->variables = variable->next;
        free(variable->name);
        free(variable);
    }
}
