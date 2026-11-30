/*
 * Analisador sintático descendente recursivo (LL(1)).
 * Cada regra da gramática (ver README / relatório) é uma função.
 *
 * programa       -> { declaracao } FIM
 * declaracao     -> decl_var | decl_funcao | comando
 * decl_var       -> ("let" | "const") IDENT [ "=" expressao ] ";"
 * decl_funcao    -> "function" IDENT "(" [ IDENT { "," IDENT } ] ")" bloco
 * comando        -> bloco | cmd_if | cmd_while | cmd_return | cmd_break | expressao ";"
 * bloco          -> "{" { declaracao } "}"
 * cmd_if         -> "if" "(" expressao ")" comando [ "else" comando ]
 * cmd_while      -> "while" "(" expressao ")" comando
 * cmd_return     -> "return" [ expressao ] ";"
 * cmd_break      -> "break" ";"
 * expressao      -> atribuicao
 * atribuicao     -> ou [ "=" atribuicao ]
 * ou             -> e { "||" e }
 * e              -> igualdade { "&&" igualdade }
 * igualdade      -> relacional { ("==" | "!=" | "===" | "!==") relacional }
 * relacional     -> aditiva { ("<" | "<=" | ">" | ">=") aditiva }
 * aditiva        -> multiplicativa { ("+" | "-") multiplicativa }
 * multiplicativa -> unaria { ("*" | "/" | "%") unaria }
 * unaria         -> ("!" | "-") unaria | posfixa
 * posfixa        -> primaria { "(" [ expressao { "," expressao } ] ")" | "." IDENT }
 * primaria       -> NUMERO | STRING | "true" | "false" | "null" | IDENT | "(" expressao ")"
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include "parser.h"


static No *declaracao(Parser *p);
static No *comando(Parser *p);
static No *expressao(Parser *p);


static const Token *atual(const Parser *p) {
    return &p->tokens->itens[p->pos];
}

static int verificar(const Parser *p, TipoToken tipo) {
    return atual(p)->tipo == tipo;
}

static const Token *avancar(Parser *p) {
    const Token *t = atual(p);
    if (t->tipo != TK_FIM) {
        p->pos++;
    }
    return t;
}

static int aceitar(Parser *p, TipoToken tipo) {
    if (verificar(p, tipo)) {
        avancar(p);
        return 1;
    }
    return 0;
}

static const char *descrever(const Token *t) {
    return (t->tipo == TK_FIM) ? "fim do arquivo" : t->lexema;
}


/* Em modo pânico os erros seguintes são ignorados até sincronizar,
 * para um erro não gerar uma cascata de mensagens. */
static void erro_sintatico(Parser *p, const Token *t, const char *formato, ...) {

    if (p->panico) {
        return;
    }

    char msg[200];
    va_list args;
    va_start(args, formato);
    vsnprintf(msg, sizeof msg, formato, args);
    va_end(args);

    erros_adicionar(p->lista_erros, FASE_SINTATICA, t->linha, t->coluna,
                    "%s, encontrado '%s'", msg, descrever(t));
    p->erros++;
    p->panico = 1;
}

static const Token *esperar(Parser *p, TipoToken tipo, const char *o_que) {

    if (verificar(p, tipo)) {
        return avancar(p);
    }

    /* ';' faltando: aponta para o fim da linha anterior, onde ele deveria estar. */
    if (tipo == TK_PONTO_VIRGULA && p->pos > 0 && !p->panico) {
        const Token *anterior = &p->tokens->itens[p->pos - 1];
        erros_adicionar(p->lista_erros, FASE_SINTATICA, anterior->linha, anterior->coluna,
                        "esperado %s, depois de '%s'", o_que, anterior->lexema);
        p->erros++;
        p->panico = 1;
        return NULL;
    }

    erro_sintatico(p, atual(p), "esperado %s", o_que);
    return NULL;
}

/* Recuperação em modo pânico: descarta tokens até o fim do comando
 * (';'), o fim de um bloco ('}') ou o início de um novo comando. */
static void sincronizar(Parser *p, size_t inicio_comando) {

    while (!verificar(p, TK_FIM)) {
        if (aceitar(p, TK_PONTO_VIRGULA)) {
            break;
        }
        TipoToken t = atual(p)->tipo;
        if (t == TK_FECHA_CHAVE || t == TK_LET || t == TK_CONST || t == TK_FUNCTION ||
            t == TK_IF || t == TK_WHILE || t == TK_RETURN || t == TK_BREAK) {
            break;
        }
        avancar(p);
    }

    /* Garante progresso: se o comando não consumiu nada, descarta um token. */
    if (p->pos == inicio_comando) {
        avancar(p);
    }
    p->panico = 0;
}


/* ---------------------------- Expressões ---------------------------- */

static No *primaria(Parser *p) {

    const Token *t = atual(p);

    switch (t->tipo) {
        case TK_NUMERO:
            avancar(p);
            return ast_novo(NO_NUMERO, t->lexema, t->linha, t->coluna);
        case TK_STRING:
            avancar(p);
            return ast_novo(NO_STRING, t->lexema, t->linha, t->coluna);
        case TK_TRUE:
        case TK_FALSE:
            avancar(p);
            return ast_novo(NO_BOOLEANO, t->lexema, t->linha, t->coluna);
        case TK_NULL:
            avancar(p);
            return ast_novo(NO_NULO, t->lexema, t->linha, t->coluna);
        case TK_IDENTIFICADOR:
            avancar(p);
            return ast_novo(NO_IDENTIFICADOR, t->lexema, t->linha, t->coluna);
        case TK_ABRE_PAREN: {
            avancar(p);
            No *dentro = expressao(p);
            esperar(p, TK_FECHA_PAREN, "')' para fechar a expressao");
            return dentro;
        }
        default:
            erro_sintatico(p, t, "esperada uma expressao");
            return NULL;
    }
}

static No *posfixa(Parser *p) {

    No *no = primaria(p);

    for (;;) {
        const Token *t = atual(p);

        if (aceitar(p, TK_ABRE_PAREN)) {
            No *chamada = ast_novo(NO_CHAMADA, NULL, t->linha, t->coluna);
            ast_adicionar(chamada, no);
            if (!verificar(p, TK_FECHA_PAREN)) {
                do {
                    ast_adicionar(chamada, expressao(p));
                } while (aceitar(p, TK_VIRGULA));
            }
            esperar(p, TK_FECHA_PAREN, "')' para fechar a chamada de funcao");
            no = chamada;
        } else if (aceitar(p, TK_PONTO)) {
            const Token *nome = esperar(p, TK_IDENTIFICADOR, "nome da propriedade depois de '.'");
            No *membro = ast_novo(NO_MEMBRO, nome ? nome->lexema : "?", t->linha, t->coluna);
            ast_adicionar(membro, no);
            no = membro;
        } else {
            return no;
        }
    }
}

static No *unaria(Parser *p) {

    const Token *t = atual(p);

    if (verificar(p, TK_NAO) || verificar(p, TK_MENOS)) {
        avancar(p);
        No *no = ast_novo(NO_UNARIO, t->lexema, t->linha, t->coluna);
        no->operador = t->tipo;
        ast_adicionar(no, unaria(p));
        return no;
    }
    return posfixa(p);
}

/* Monta um nó binário: esquerda <op> direita */
static No *binario(const Token *op, No *esquerda, No *direita) {
    No *no = ast_novo(NO_BINARIO, op->lexema, op->linha, op->coluna);
    no->operador = op->tipo;
    ast_adicionar(no, esquerda);
    ast_adicionar(no, direita);
    return no;
}

static No *multiplicativa(Parser *p) {
    No *no = unaria(p);
    while (verificar(p, TK_VEZES) || verificar(p, TK_DIVIDIDO) || verificar(p, TK_RESTO)) {
        const Token *op = avancar(p);
        no = binario(op, no, unaria(p));
    }
    return no;
}

static No *aditiva(Parser *p) {
    No *no = multiplicativa(p);
    while (verificar(p, TK_MAIS) || verificar(p, TK_MENOS)) {
        const Token *op = avancar(p);
        no = binario(op, no, multiplicativa(p));
    }
    return no;
}

static No *relacional(Parser *p) {
    No *no = aditiva(p);
    while (verificar(p, TK_MENOR) || verificar(p, TK_MENOR_IGUAL) ||
           verificar(p, TK_MAIOR) || verificar(p, TK_MAIOR_IGUAL)) {
        const Token *op = avancar(p);
        no = binario(op, no, aditiva(p));
    }
    return no;
}

static No *igualdade(Parser *p) {
    No *no = relacional(p);
    while (verificar(p, TK_IGUAL) || verificar(p, TK_DIFERENTE) ||
           verificar(p, TK_ESTRITO_IGUAL) || verificar(p, TK_ESTRITO_DIFERENTE)) {
        const Token *op = avancar(p);
        no = binario(op, no, relacional(p));
    }
    return no;
}

static No *logico_e(Parser *p) {
    No *no = igualdade(p);
    while (verificar(p, TK_E)) {
        const Token *op = avancar(p);
        no = binario(op, no, igualdade(p));
    }
    return no;
}

static No *logico_ou(Parser *p) {
    No *no = logico_e(p);
    while (verificar(p, TK_OU)) {
        const Token *op = avancar(p);
        no = binario(op, no, logico_e(p));
    }
    return no;
}

static No *atribuicao(Parser *p) {

    No *alvo = logico_ou(p);

    if (verificar(p, TK_ATRIBUICAO)) {
        const Token *op = avancar(p);
        No *valor = atribuicao(p);

        if (alvo != NULL && alvo->tipo == NO_IDENTIFICADOR) {
            No *no = ast_novo(NO_ATRIBUICAO, alvo->texto, alvo->linha, alvo->coluna);
            ast_adicionar(no, valor);
            ast_liberar(alvo);
            return no;
        }

        erro_sintatico(p, op, "lado esquerdo da atribuicao deve ser uma variavel");
        ast_liberar(alvo);
        ast_liberar(valor);
        return NULL;
    }
    return alvo;
}

static No *expressao(Parser *p) {
    return atribuicao(p);
}


/* ----------------------------- Comandos ----------------------------- */

static No *bloco(Parser *p) {

    const Token *t = atual(p);
    No *no = ast_novo(NO_BLOCO, NULL, t->linha, t->coluna);

    esperar(p, TK_ABRE_CHAVE, "'{' para abrir o bloco");
    while (!verificar(p, TK_FECHA_CHAVE) && !verificar(p, TK_FIM)) {
        ast_adicionar(no, declaracao(p));
    }
    esperar(p, TK_FECHA_CHAVE, "'}' para fechar o bloco");
    return no;
}

static No *cmd_if(Parser *p) {

    const Token *t = avancar(p);
    No *no = ast_novo(NO_IF, NULL, t->linha, t->coluna);

    esperar(p, TK_ABRE_PAREN, "'(' depois de if");
    ast_adicionar(no, expressao(p));
    esperar(p, TK_FECHA_PAREN, "')' depois da condicao do if");
    ast_adicionar(no, comando(p));

    if (aceitar(p, TK_ELSE)) {
        ast_adicionar(no, comando(p));
    }
    return no;
}

static No *cmd_while(Parser *p) {

    const Token *t = avancar(p);
    No *no = ast_novo(NO_WHILE, NULL, t->linha, t->coluna);

    esperar(p, TK_ABRE_PAREN, "'(' depois de while");
    ast_adicionar(no, expressao(p));
    esperar(p, TK_FECHA_PAREN, "')' depois da condicao do while");
    ast_adicionar(no, comando(p));
    return no;
}

static No *cmd_return(Parser *p) {

    const Token *t = avancar(p);
    No *no = ast_novo(NO_RETURN, NULL, t->linha, t->coluna);

    if (!verificar(p, TK_PONTO_VIRGULA)) {
        ast_adicionar(no, expressao(p));
    }
    esperar(p, TK_PONTO_VIRGULA, "';' depois do return");
    return no;
}

static No *cmd_break(Parser *p) {

    const Token *t = avancar(p);
    No *no = ast_novo(NO_BREAK, NULL, t->linha, t->coluna);

    esperar(p, TK_PONTO_VIRGULA, "';' depois do break");
    return no;
}

static No *comando(Parser *p) {

    const Token *t = atual(p);

    switch (t->tipo) {
        case TK_ABRE_CHAVE: return bloco(p);
        case TK_IF:         return cmd_if(p);
        case TK_WHILE:      return cmd_while(p);
        case TK_RETURN:     return cmd_return(p);
        case TK_BREAK:      return cmd_break(p);

        case TK_LET:
        case TK_CONST:
        case TK_FUNCTION:
            erro_sintatico(p, t, "declaracao nao permitida aqui (use um bloco { })");
            return NULL;

        default: {
            No *no = ast_novo(NO_EXPRESSAO, NULL, t->linha, t->coluna);
            ast_adicionar(no, expressao(p));
            esperar(p, TK_PONTO_VIRGULA, "';' no fim do comando");
            return no;
        }
    }
}

static No *decl_var(Parser *p) {

    const Token *t = avancar(p);
    const Token *nome = esperar(p, TK_IDENTIFICADOR, "nome da variavel");

    No *no = ast_novo(NO_DECL_VAR, nome ? nome->lexema : "?",
                      nome ? nome->linha : t->linha, nome ? nome->coluna : t->coluna);
    no->constante = (t->tipo == TK_CONST);

    if (aceitar(p, TK_ATRIBUICAO)) {
        ast_adicionar(no, expressao(p));
    } else if (no->constante) {
        erro_sintatico(p, atual(p), "const precisa de valor inicial ('=')");
    }

    esperar(p, TK_PONTO_VIRGULA, "';' no fim da declaracao");
    return no;
}

static No *decl_funcao(Parser *p) {

    const Token *t = avancar(p);
    const Token *nome = esperar(p, TK_IDENTIFICADOR, "nome da funcao");

    No *no = ast_novo(NO_DECL_FUNCAO, nome ? nome->lexema : "?",
                      nome ? nome->linha : t->linha, nome ? nome->coluna : t->coluna);

    const Token *abre = atual(p);
    No *params = ast_novo(NO_PARAMETROS, NULL, abre->linha, abre->coluna);
    ast_adicionar(no, params);

    esperar(p, TK_ABRE_PAREN, "'(' depois do nome da funcao");
    if (!verificar(p, TK_FECHA_PAREN)) {
        do {
            const Token *param = esperar(p, TK_IDENTIFICADOR, "nome do parametro");
            if (param != NULL) {
                ast_adicionar(params, ast_novo(NO_PARAMETRO, param->lexema, param->linha, param->coluna));
            }
        } while (aceitar(p, TK_VIRGULA));
    }
    esperar(p, TK_FECHA_PAREN, "')' depois dos parametros");

    ast_adicionar(no, bloco(p));
    return no;
}

static No *declaracao_interna(Parser *p) {
    switch (atual(p)->tipo) {
        case TK_LET:
        case TK_CONST:    return decl_var(p);
        case TK_FUNCTION: return decl_funcao(p);
        default:          return comando(p);
    }
}

static No *declaracao(Parser *p) {
    size_t inicio = p->pos;
    No *no = declaracao_interna(p);
    if (p->panico) {
        sincronizar(p, inicio);
    }
    return no;
}


No *analisar_sintatico(Parser *p, const VetorTokens *tokens, ListaErros *lista_erros) {

    p->tokens = tokens;
    p->pos = 0;
    p->erros = 0;
    p->panico = 0;
    p->lista_erros = lista_erros;

    No *programa = ast_novo(NO_PROGRAMA, NULL, 1, 1);
    while (!verificar(p, TK_FIM)) {
        ast_adicionar(programa, declaracao(p));
    }
    return programa;
}
