#ifndef AST_H
#define AST_H

#include <stddef.h>
#include "lexer.h"


typedef enum {
    /* Declarações e comandos */
    NO_PROGRAMA,
    NO_DECL_VAR,        /* texto = nome; constante = 1 se const; filho[0] = valor inicial (opcional) */
    NO_DECL_FUNCAO,     /* texto = nome; filho[0] = NO_PARAMETROS; filho[1] = NO_BLOCO */
    NO_PARAMETROS,      /* filhos = NO_PARAMETRO */
    NO_PARAMETRO,       /* texto = nome */
    NO_BLOCO,           /* filhos = comandos */
    NO_IF,              /* filho[0] = condição; filho[1] = então; filho[2] = senão (opcional) */
    NO_WHILE,           /* filho[0] = condição; filho[1] = corpo */
    NO_RETURN,          /* filho[0] = valor (opcional) */
    NO_BREAK,
    NO_EXPRESSAO,       /* comando de expressão: filho[0] = expressão */

    /* Expressões */
    NO_ATRIBUICAO,      /* texto = variável; filho[0] = valor */
    NO_BINARIO,         /* texto = operador; filho[0] = esquerda; filho[1] = direita */
    NO_UNARIO,          /* texto = operador; filho[0] = operando */
    NO_CHAMADA,         /* filho[0] = função chamada; filho[1..] = argumentos */
    NO_MEMBRO,          /* texto = propriedade; filho[0] = objeto */
    NO_IDENTIFICADOR,
    NO_NUMERO,
    NO_STRING,
    NO_BOOLEANO,
    NO_NULO
} TipoNo;


typedef struct No {
    TipoNo      tipo;
    char       *texto;
    TipoToken   operador;
    int         constante;
    int         linha;
    int         coluna;

    struct No **filhos;
    size_t      qtd_filhos;
    size_t      cap_filhos;
} No;


No   *ast_novo(TipoNo tipo, const char *texto, int linha, int coluna);
void  ast_adicionar(No *pai, No *filho);
No   *ast_filho(const No *no, size_t i);
void  ast_imprimir(const No *raiz);
void  ast_liberar(No *no);

#endif
