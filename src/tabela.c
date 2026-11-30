#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tabela.h"


/* Função hash djb2 */
static size_t hash(const char *s) {
    size_t h = 5381;
    while (*s) {
        h = h * 33 + (unsigned char)*s;
        s++;
    }
    return h;
}

static void *alocar(size_t tamanho) {
    void *p = malloc(tamanho);
    if (p == NULL) {
        fprintf(stderr, "Memoria insuficiente\n");
        exit(1);
    }
    return p;
}


void tabela_iniciar(TabelaHash *t, size_t num_baldes) {
    t->num_baldes = num_baldes;
    t->baldes = calloc(num_baldes, sizeof(Entrada *));
    if (t->baldes == NULL) {
        fprintf(stderr, "Memoria insuficiente\n");
        exit(1);
    }
    t->qtd = 0;
    t->ordem = NULL;
    t->cap_ordem = 0;
}

void *tabela_buscar(const TabelaHash *t, const char *chave) {
    size_t i = hash(chave) % t->num_baldes;
    for (Entrada *e = t->baldes[i]; e != NULL; e = e->proxima) {
        if (strcmp(e->chave, chave) == 0) {
            return e->valor;
        }
    }
    return NULL;
}

/* Devolve 1 se inseriu, 0 se a chave já existia. */
int tabela_inserir(TabelaHash *t, const char *chave, void *valor) {

    if (tabela_buscar(t, chave) != NULL) {
        return 0;
    }

    Entrada *e = alocar(sizeof(Entrada));
    e->chave = alocar(strlen(chave) + 1);
    strcpy(e->chave, chave);
    e->valor = valor;

    size_t i = hash(chave) % t->num_baldes;
    e->proxima = t->baldes[i];
    t->baldes[i] = e;

    if (t->qtd == t->cap_ordem) {
        size_t nova_cap = (t->cap_ordem == 0) ? 16 : t->cap_ordem * 2;
        Entrada **nova = realloc(t->ordem, nova_cap * sizeof(Entrada *));
        if (nova == NULL) {
            fprintf(stderr, "Memoria insuficiente\n");
            exit(1);
        }
        t->ordem = nova;
        t->cap_ordem = nova_cap;
    }
    t->ordem[t->qtd] = e;
    t->qtd++;
    return 1;
}

size_t tabela_qtd(const TabelaHash *t) {
    return t->qtd;
}

void *tabela_valor_na_ordem(const TabelaHash *t, size_t i) {
    return (i < t->qtd) ? t->ordem[i]->valor : NULL;
}

void tabela_liberar(TabelaHash *t, void (*liberar_valor)(void *)) {
    for (size_t i = 0; i < t->qtd; i++) {
        Entrada *e = t->ordem[i];
        if (liberar_valor != NULL) {
            liberar_valor(e->valor);
        }
        free(e->chave);
        free(e);
    }
    free(t->ordem);
    free(t->baldes);
    t->baldes = NULL;
    t->ordem = NULL;
    t->qtd = 0;
    t->cap_ordem = 0;
}
