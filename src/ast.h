#ifndef AST_H
#define AST_H

#include <stddef.h>
#include "lexer.h"


typedef enum {

    NO_PROGRAMA,
    NO_DECL_VAR,
    NO_DECL_FUNCAO,
    NO_PARAMETROS,
    NO_PARAMETRO,
    NO_BLOCO,
    NO_IF,
    NO_WHILE,
    NO_RETURN,
    NO_BREAK,
    NO_EXPRESSAO,


    NO_ATRIBUICAO,
    NO_BINARIO,
    NO_UNARIO,
    NO_CHAMADA,
    NO_MEMBRO,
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
