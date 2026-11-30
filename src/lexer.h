#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>
#include "erros.h"
#include "tabela.h"


typedef enum {
    /* Palavras reservadas */
    TK_LET, TK_CONST, TK_FUNCTION, TK_RETURN,
    TK_IF, TK_ELSE, TK_WHILE, TK_BREAK,

    /* Literais */
    TK_NUMERO, TK_STRING, TK_TRUE, TK_FALSE, TK_NULL,

    /* Identificador */
    TK_IDENTIFICADOR,

    /* Operadores aritméticos */
    TK_MAIS, TK_MENOS, TK_VEZES, TK_DIVIDIDO, TK_RESTO,

    /* Operadores relacionais */
    TK_IGUAL, TK_ESTRITO_IGUAL, TK_DIFERENTE, TK_ESTRITO_DIFERENTE,
    TK_MENOR, TK_MENOR_IGUAL, TK_MAIOR, TK_MAIOR_IGUAL,

    /* Operadores lógicos */
    TK_E, TK_OU, TK_NAO,

    /* Atribuição */
    TK_ATRIBUICAO,

    /* Delimitadores */
    TK_ABRE_PAREN, TK_FECHA_PAREN, TK_ABRE_CHAVE, TK_FECHA_CHAVE,
    TK_PONTO_VIRGULA, TK_VIRGULA, TK_PONTO,

    /* Fim de arquivo */
    TK_FIM,

    TK_QTD_TIPOS
} TipoToken;


typedef struct {
    TipoToken tipo;
    char     *lexema;
    int       linha;
    int       coluna;
} Token;


typedef struct {
    Token  *itens;
    size_t  qtd;
    size_t  cap;
} VetorTokens;


/* Entrada da tabela de símbolos inicial (produzida pelo léxico) */
typedef struct {
    const char *nome;
    int         linha;
    int         coluna;
    int         ocorrencias;
} SimboloLexico;


typedef struct {
    const char  *fonte;
    size_t       pos;
    int          linha;
    int          coluna;
    int          erros;
    VetorTokens  tokens;
    TabelaHash   simbolos;
    ListaErros  *lista_erros;
} Lexer;


const char *nome_token(TipoToken tipo);


void vetor_iniciar(VetorTokens *v);
int  vetor_adicionar(VetorTokens *v, Token t);
void vetor_liberar(VetorTokens *v);


void lexer_iniciar(Lexer *lx, const char *fonte, ListaErros *lista_erros);
int  analisar_lexico(Lexer *lx);
void lexer_liberar(Lexer *lx);

void imprimir_tokens(const VetorTokens *v);
void imprimir_simbolos_lexicos(const Lexer *lx);

#endif
