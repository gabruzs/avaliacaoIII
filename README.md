# Linguagem de expressões com Flex e Bison

Interpretador em C para programas com variáveis numéricas, operações aritméticas,
condicionais e impressão. O Flex identifica os tokens, o Bison analisa a gramática
e o interpretador avalia as expressões à medida que lê as instruções.

## Compilar e executar

Pré-requisitos de compilação: compilador C11, GNU Make 4.3 ou mais recente,
Flex 2.6 e Bison 3.8. A suíte de testes usa Python 3.

```sh
make
./build/linguagem programa.txt
```

Também é possível fornecer o programa pela entrada padrão.

```sh
printf 'x = 3\nprint pow(x, 2)\n' | ./build/linguagem
make test
```

## Sintaxe

- Atribua com `nome = expressão`. A primeira atribuição cria a variável.
  Os nomes começam com uma letra ASCII ou `_` e podem conter números a partir
  do segundo caractere. Maiúsculas e minúsculas são distintas.
- Use números inteiros, decimais com ponto ou em notação científica.
  As expressões aceitam `+`, `-`, `*`, `/`, sinais unários e parênteses.
- Use `sqrt(expressão)` para calcular a raiz quadrada e `pow(base, expoente)`
  para calcular uma potência.
- Use `print argumento, argumento, ...` para imprimir um ou mais argumentos.
  Cada argumento pode ser um texto entre aspas duplas ou uma expressão. A saída
  separa os argumentos com um espaço e termina com uma quebra de linha.
  Os textos aceitam `\"`, `\\`, `\n`, `\r` e `\t`.
- Em `print`, um identificador isolado exibe o valor da variável, se ela existir,
  ou o próprio nome como texto. Em expressões numéricas, todas as variáveis
  usadas precisam ter sido definidas.
- Escreva `if condição` em uma linha e uma atribuição ou um `print` na linha
  seguinte. A indentação é opcional. A condição aceita `==`, `!=`, `<`, `<=`,
  `>` e `>=`. Uma condição numérica é verdadeira quando seu valor é diferente
  de zero.

Erros léxicos, sintáticos e de avaliação interrompem a execução. O interpretador
informa a linha do erro na saída de diagnóstico e retorna um código diferente
de zero.

## Exemplo

```text
a = 9
b = 3
c = 7
parcial = a + b
if parcial > c
    print aprovado
total = 3
if parcial > 5
    total = total + 1
r = sqrt(2)
print "Raiz de 2 =", r
print pow(r, 2)
print "Total =", total
```

Saída esperada

```text
aprovado
Raiz de 2 = 1.4142135623731
2
Total = 4
```
