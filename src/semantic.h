#ifndef SEMANTIC_H
#define SEMANTIC_H

#include <stddef.h>
#include "ast.h"
#include "tabela.h"
#include "erros.h"


typedef enum {
    TIPO_DESCONHECIDO,
    TIPO_NUMERO,
    TIPO_STRING,
    TIPO_BOOLEANO,
    TIPO_NULO,
    TIPO_FUNCAO,
    TIPO_OBJETO
} Tipo;

typedef enum {
    CAT_VARIAVEL,
    CAT_CONSTANTE,
    CAT_FUNCAO,
    CAT_PARAMETRO,
    CAT_NATIVO
} Categoria;


typedef struct Simbolo {
    char      *nome;
    Categoria  categoria;
    Tipo       tipo;
    int        linha;
    int        coluna;
    int        nivel;
    char      *escopo;

    /* Somente funções */
    int              num_params;
    Tipo            *tipos_params;
    struct Simbolo **params;
    Tipo             retorno;
} Simbolo;


typedef struct Escopo {
    TabelaHash     tabela;
    struct Escopo *pai;
    int            nivel;
    char          *nome;
} Escopo;


typedef struct {
    Escopo     *atual;
    Simbolo   **registro;
    size_t      qtd;
    size_t      cap;
    int         erros;
    int         dentro_loop;
    Simbolo    *funcao_atual;
    ListaErros *lista_erros;
} Semantico;


int  analisar_semantico(Semantico *s, const No *programa, ListaErros *lista_erros);
void imprimir_tabela_simbolos(const Semantico *s);
void semantico_liberar(Semantico *s);

#endif
