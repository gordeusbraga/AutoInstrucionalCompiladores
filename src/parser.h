#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"
#include "ast.h"
#include "erros.h"


typedef struct {
    const VetorTokens *tokens;
    size_t             pos;
    int                erros;
    int                panico;
    ListaErros        *lista_erros;
} Parser;


No *analisar_sintatico(Parser *p, const VetorTokens *tokens, ListaErros *lista_erros);

#endif
