#ifndef TABELA_H
#define TABELA_H

#include <stddef.h>

/*
 * Tabela hash com encadeamento (chave: string, valor: ponteiro genérico).
 * Também guarda a ordem de inserção, para imprimir na ordem em que os
 * nomes aparecem no código.
 */

typedef struct Entrada {
    char           *chave;
    void           *valor;
    struct Entrada *proxima;
} Entrada;

typedef struct {
    Entrada **baldes;
    size_t    num_baldes;
    size_t    qtd;

    Entrada **ordem;
    size_t    cap_ordem;
} TabelaHash;


void   tabela_iniciar(TabelaHash *t, size_t num_baldes);
void  *tabela_buscar(const TabelaHash *t, const char *chave);
int    tabela_inserir(TabelaHash *t, const char *chave, void *valor);
size_t tabela_qtd(const TabelaHash *t);
void  *tabela_valor_na_ordem(const TabelaHash *t, size_t i);
void   tabela_liberar(TabelaHash *t, void (*liberar_valor)(void *));

#endif
