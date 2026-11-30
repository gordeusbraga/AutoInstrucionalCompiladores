#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"


No *ast_novo(TipoNo tipo, const char *texto, int linha, int coluna) {

    No *no = malloc(sizeof(No));
    if (no == NULL) {
        fprintf(stderr, "Memoria insuficiente\n");
        exit(1);
    }

    no->tipo = tipo;
    no->texto = NULL;
    if (texto != NULL) {
        no->texto = malloc(strlen(texto) + 1);
        if (no->texto == NULL) {
            fprintf(stderr, "Memoria insuficiente\n");
            exit(1);
        }
        strcpy(no->texto, texto);
    }
    no->operador = TK_FIM;
    no->constante = 0;
    no->linha = linha;
    no->coluna = coluna;
    no->filhos = NULL;
    no->qtd_filhos = 0;
    no->cap_filhos = 0;
    return no;
}

void ast_adicionar(No *pai, No *filho) {

    if (pai == NULL || filho == NULL) {
        return;
    }

    if (pai->qtd_filhos == pai->cap_filhos) {
        size_t nova_cap = (pai->cap_filhos == 0) ? 4 : pai->cap_filhos * 2;
        No **novo = realloc(pai->filhos, nova_cap * sizeof(No *));
        if (novo == NULL) {
            fprintf(stderr, "Memoria insuficiente\n");
            exit(1);
        }
        pai->filhos = novo;
        pai->cap_filhos = nova_cap;
    }

    pai->filhos[pai->qtd_filhos] = filho;
    pai->qtd_filhos++;
}

No *ast_filho(const No *no, size_t i) {
    return (no != NULL && i < no->qtd_filhos) ? no->filhos[i] : NULL;
}


static void imprimir_no(const No *no, int nivel) {

    for (int i = 0; i < nivel; i++) {
        printf("  ");
    }

    switch (no->tipo) {
        case NO_PROGRAMA:      printf("Programa"); break;
        case NO_DECL_VAR:      printf("DeclVar %s %s", no->constante ? "const" : "let", no->texto); break;
        case NO_DECL_FUNCAO:   printf("DeclFuncao %s", no->texto); break;
        case NO_PARAMETROS:    printf("Parametros"); break;
        case NO_PARAMETRO:     printf("Parametro %s", no->texto); break;
        case NO_BLOCO:         printf("Bloco"); break;
        case NO_IF:            printf("If"); break;
        case NO_WHILE:         printf("While"); break;
        case NO_RETURN:        printf("Return"); break;
        case NO_BREAK:         printf("Break"); break;
        case NO_EXPRESSAO:     printf("ComandoExpressao"); break;
        case NO_ATRIBUICAO:    printf("Atribuicao %s", no->texto); break;
        case NO_BINARIO:       printf("Binario %s", no->texto); break;
        case NO_UNARIO:        printf("Unario %s", no->texto); break;
        case NO_CHAMADA:       printf("Chamada"); break;
        case NO_MEMBRO:        printf("Membro .%s", no->texto); break;
        case NO_IDENTIFICADOR: printf("Identificador %s", no->texto); break;
        case NO_NUMERO:        printf("Numero %s", no->texto); break;
        case NO_STRING:        printf("String %s", no->texto); break;
        case NO_BOOLEANO:      printf("Booleano %s", no->texto); break;
        case NO_NULO:          printf("Nulo"); break;
    }

    if (no->tipo != NO_PROGRAMA) {
        printf("  [linha %d]", no->linha);
    }
    printf("\n");

    for (size_t i = 0; i < no->qtd_filhos; i++) {
        imprimir_no(no->filhos[i], nivel + 1);
    }
}

void ast_imprimir(const No *raiz) {
    if (raiz != NULL) {
        imprimir_no(raiz, 0);
    }
}

void ast_liberar(No *no) {
    if (no == NULL) {
        return;
    }
    for (size_t i = 0; i < no->qtd_filhos; i++) {
        ast_liberar(no->filhos[i]);
    }
    free(no->filhos);
    free(no->texto);
    free(no);
}
