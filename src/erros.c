#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include "erros.h"


static const char *NOME_FASE[] = {
    [FASE_LEXICA]    = "Lexico",
    [FASE_SINTATICA] = "Sintatico",
    [FASE_SEMANTICA] = "Semantico",
};


void erros_iniciar(ListaErros *lista) {
    lista->itens = NULL;
    lista->qtd = 0;
    lista->cap = 0;
}

void erros_adicionar(ListaErros *lista, FaseErro fase, int linha, int coluna, const char *formato, ...) {

    char buffer[256];
    va_list args;
    va_start(args, formato);
    vsnprintf(buffer, sizeof buffer, formato, args);
    va_end(args);

    if (lista->qtd == lista->cap) {
        size_t nova_cap = (lista->cap == 0) ? 16 : lista->cap * 2;
        Erro *novo = realloc(lista->itens, nova_cap * sizeof(Erro));
        if (novo == NULL) {
            fprintf(stderr, "Memoria insuficiente\n");
            exit(1);
        }
        lista->itens = novo;
        lista->cap = nova_cap;
    }

    char *mensagem = malloc(strlen(buffer) + 1);
    if (mensagem == NULL) {
        fprintf(stderr, "Memoria insuficiente\n");
        exit(1);
    }
    strcpy(mensagem, buffer);

    Erro *e = &lista->itens[lista->qtd++];
    e->fase     = fase;
    e->linha    = linha;
    e->coluna   = coluna;
    e->mensagem = mensagem;
}

size_t erros_contar(const ListaErros *lista, FaseErro fase) {
    size_t total = 0;
    for (size_t i = 0; i < lista->qtd; i++) {
        if (lista->itens[i].fase == fase) {
            total++;
        }
    }
    return total;
}

void erros_imprimir(const ListaErros *lista) {

    if (lista->qtd == 0) {
        printf("Nenhum erro encontrado.\n");
        return;
    }

    printf("%-4s  %-10s  %-6s  %-6s  %s\n", "#", "Fase", "Linha", "Coluna", "Mensagem");
    printf("----  ----------  ------  ------  ----------------------------------------\n");
    for (size_t i = 0; i < lista->qtd; i++) {
        const Erro *e = &lista->itens[i];
        printf("%-4zu  %-10s  %-6d  %-6d  %s\n",
               i + 1, NOME_FASE[e->fase], e->linha, e->coluna, e->mensagem);
    }
}

void erros_liberar(ListaErros *lista) {
    for (size_t i = 0; i < lista->qtd; i++) {
        free(lista->itens[i].mensagem);
    }
    free(lista->itens);
    erros_iniciar(lista);
}
