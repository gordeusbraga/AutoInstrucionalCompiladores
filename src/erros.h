#ifndef ERROS_H
#define ERROS_H

#include <stddef.h>


typedef enum {
    FASE_LEXICA,
    FASE_SINTATICA,
    FASE_SEMANTICA
} FaseErro;

typedef struct {
    FaseErro fase;
    int      linha;
    int      coluna;
    char    *mensagem;
} Erro;

typedef struct {
    Erro   *itens;
    size_t  qtd;
    size_t  cap;
} ListaErros;


void   erros_iniciar(ListaErros *lista);
void   erros_adicionar(ListaErros *lista, FaseErro fase, int linha, int coluna, const char *formato, ...);
size_t erros_contar(const ListaErros *lista, FaseErro fase);
void   erros_imprimir(const ListaErros *lista);
void   erros_liberar(ListaErros *lista);

#endif
