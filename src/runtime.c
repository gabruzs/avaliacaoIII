#include "runtime.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    EXPR_NUMBER,
    EXPR_TEXT,
    EXPR_VARIABLE,
    EXPR_OPERATION
} ExprKind;

struct Expr {
    ExprKind kind;
    int line;
    union {
        double number;
        char *text;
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

struct PrintArgument {
    Expr *expr;
    double number;
    const char *text;
    PrintArgument *next;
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

Expr *expr_text(char *text, int line)
{
    Expr *expr = allocate(sizeof *expr);
    *expr = (Expr){.kind = EXPR_TEXT, .line = line, .value.text = text};
    return expr;
}

Expr *expr_variable(char *name, int line)
{
    Expr *expr = allocate(sizeof *expr);
    *expr = (Expr){.kind = EXPR_VARIABLE, .line = line, .value.text = name};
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
    if (expr->kind == EXPR_VARIABLE || expr->kind == EXPR_TEXT) {
        free(expr->value.text);
    } else if (expr->kind == EXPR_OPERATION) {
        expr_destroy(expr->value.operation.left);
        expr_destroy(expr->value.operation.right);
    }
    free(expr);
}

PrintArgs print_args_append(PrintArgs args, Expr *expr)
{
    PrintArgument *argument = allocate(sizeof *argument);
    *argument = (PrintArgument){.expr = expr};

    if (args.last) {
        args.last->next = argument;
    } else {
        args.first = argument;
    }
    args.last = argument;
    return args;
}

void print_args_destroy(PrintArgs args)
{
    PrintArgument *argument = args.first;
    while (argument) {
        PrintArgument *next = argument->next;
        expr_destroy(argument->expr);
        free(argument);
        argument = next;
    }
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
        break;
    case OP_SUBTRACT:
        *result = left - right;
        break;
    case OP_MULTIPLY:
        *result = left * right;
        break;
    case OP_DIVIDE:
        if (right == 0) {
            fprintf(stderr, "Linha %d: divisão por zero.\n", expr->line);
            return false;
        }
        *result = left / right;
        break;
    case OP_POSITIVE:
    case OP_GROUP:
        *result = left;
        break;
    case OP_NEGATE:
        *result = -left;
        break;
    case OP_SQRT:
        if (left < 0) {
            fprintf(stderr, "Linha %d: sqrt exige um argumento não negativo.\n", expr->line);
            return false;
        }
        *result = sqrt(left);
        break;
    case OP_POW:
        *result = pow(left, right);
        break;
    case OP_EQUAL:
        *result = left == right;
        break;
    case OP_NOT_EQUAL:
        *result = left != right;
        break;
    case OP_LESS:
        *result = left < right;
        break;
    case OP_LESS_EQUAL:
        *result = left <= right;
        break;
    case OP_GREATER:
        *result = left > right;
        break;
    case OP_GREATER_EQUAL:
        *result = left >= right;
        break;
    }

    if (!isfinite(*result)) {
        fprintf(stderr, "Linha %d: resultado numérico não finito.\n", expr->line);
        return false;
    }
    return true;
}

static bool evaluate(const Runtime *runtime, const Expr *expr, double *result)
{
    switch (expr->kind) {
    case EXPR_NUMBER:
        *result = expr->value.number;
        return true;
    case EXPR_TEXT:
        fprintf(stderr, "Linha %d: expressão numérica esperada.\n", expr->line);
        return false;
    case EXPR_VARIABLE: {
        const Variable *variable = find_variable(runtime, expr->value.text);
        if (!variable) {
            fprintf(stderr, "Linha %d: variável '%s' não definida.\n",
                    expr->line, expr->value.text);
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

bool runtime_check_condition(const Runtime *runtime, const Expr *condition, bool *execute)
{
    double value = 1;
    if (condition && !evaluate(runtime, condition, &value)) {
        return false;
    }
    *execute = value != 0;
    return true;
}

static bool evaluate_print_argument(const Runtime *runtime, PrintArgument *argument)
{
    const Expr *expr = argument->expr;
    if (expr->kind == EXPR_TEXT) {
        argument->text = expr->value.text;
        return true;
    }
    if (expr->kind == EXPR_VARIABLE) {
        const Variable *variable = find_variable(runtime, expr->value.text);
        if (variable) {
            argument->number = variable->value;
        } else {
            argument->text = expr->value.text;
        }
        return true;
    }
    return evaluate(runtime, expr, &argument->number);
}

bool runtime_print(const Runtime *runtime, PrintArgs args)
{
    for (PrintArgument *argument = args.first; argument; argument = argument->next) {
        if (!evaluate_print_argument(runtime, argument)) {
            return false;
        }
    }

    for (const PrintArgument *argument = args.first; argument; argument = argument->next) {
        if (argument != args.first) {
            putchar(' ');
        }
        if (argument->text) {
            fputs(argument->text, stdout);
        } else {
            printf("%.15g", argument->number);
        }
    }
    putchar('\n');
    return true;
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
