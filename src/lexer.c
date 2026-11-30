#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"


static const char *NOMES[TK_QTD_TIPOS] = {
    [TK_LET] = "LET", [TK_CONST] = "CONST", [TK_FUNCTION] = "FUNCTION",
    [TK_RETURN] = "RETURN", [TK_IF] = "IF", [TK_ELSE] = "ELSE",
    [TK_WHILE] = "WHILE", [TK_BREAK] = "BREAK",
    [TK_NUMERO] = "NUMERO", [TK_STRING] = "STRING", [TK_TRUE] = "TRUE",
    [TK_FALSE] = "FALSE", [TK_NULL] = "NULL",
    [TK_IDENTIFICADOR] = "IDENTIFICADOR",
    [TK_MAIS] = "MAIS", [TK_MENOS] = "MENOS", [TK_VEZES] = "VEZES",
    [TK_DIVIDIDO] = "DIVIDIDO", [TK_RESTO] = "RESTO",
    [TK_IGUAL] = "IGUAL", [TK_ESTRITO_IGUAL] = "ESTRITO_IGUAL",
    [TK_DIFERENTE] = "DIFERENTE", [TK_ESTRITO_DIFERENTE] = "ESTRITO_DIFERENTE",
    [TK_MENOR] = "MENOR", [TK_MENOR_IGUAL] = "MENOR_IGUAL",
    [TK_MAIOR] = "MAIOR", [TK_MAIOR_IGUAL] = "MAIOR_IGUAL",
    [TK_E] = "E", [TK_OU] = "OU", [TK_NAO] = "NAO",
    [TK_ATRIBUICAO] = "ATRIBUICAO",
    [TK_ABRE_PAREN] = "ABRE_PAREN", [TK_FECHA_PAREN] = "FECHA_PAREN",
    [TK_ABRE_CHAVE] = "ABRE_CHAVE", [TK_FECHA_CHAVE] = "FECHA_CHAVE",
    [TK_PONTO_VIRGULA] = "PONTO_VIRGULA", [TK_VIRGULA] = "VIRGULA",
    [TK_PONTO] = "PONTO",
    [TK_FIM] = "FIM",
};

const char *nome_token(TipoToken tipo) {
    return (tipo >= 0 && tipo < TK_QTD_TIPOS) ? NOMES[tipo] : "?";
}


typedef struct {
    const char *palavra;
    TipoToken   tipo;
} Reservada;

static const Reservada RESERVADAS[] = {
    { "let",      TK_LET      },
    { "const",    TK_CONST    },
    { "function", TK_FUNCTION },
    { "return",   TK_RETURN   },
    { "if",       TK_IF       },
    { "else",     TK_ELSE     },
    { "while",    TK_WHILE    },
    { "break",    TK_BREAK    },
    { "true",     TK_TRUE     },
    { "false",    TK_FALSE    },
    { "null",     TK_NULL     },
};

#define QTD_RESERVADAS (sizeof RESERVADAS / sizeof RESERVADAS[0])


void vetor_iniciar(VetorTokens *v) {
    v->itens = NULL;
    v->qtd = 0;
    v->cap = 0;
}

int vetor_adicionar(VetorTokens *v, Token t) {

    if (v->qtd == v->cap) {
        size_t nova_cap = (v->cap == 0) ? 16 : v->cap * 2;

        Token *novo = realloc(v->itens, nova_cap * sizeof(Token));
        if (novo == NULL) {
            return 0;
        }

        v->itens = novo;
        v->cap = nova_cap;
    }

    v->itens[v->qtd] = t;
    v->qtd++;
    return 1;
}

void vetor_liberar(VetorTokens *v) {

    for (size_t i = 0; i < v->qtd; i++) {
        free(v->itens[i].lexema);
    }
    free(v->itens);
    vetor_iniciar(v);
}


static char atual(const Lexer *lx) {
    return lx->fonte[lx->pos];
}

static char espiar(const Lexer *lx, size_t k) {
    size_t i = lx->pos;
    for (size_t j = 0; j < k; j++) {
        if (lx->fonte[i] == '\0') {
            return '\0';
        }
        i++;
    }
    return lx->fonte[i];
}

static void avancar(Lexer *lx) {
    char c = atual(lx);
    if (c == '\0') {
        return;
    }
    if (c == '\n') {
        lx->linha++;
        lx->coluna = 1;
    } else if (((unsigned char)c & 0xC0) != 0x80) {   /* não conta bytes de continuação do UTF-8 */
        lx->coluna++;
    }
    lx->pos++;
}


static int eh_espaco(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static int eh_digito(char c) {
    return c >= '0' && c <= '9';
}

static int eh_letra(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static int eh_inicio_ident(char c) {
    return eh_letra(c) || c == '_' || c == '$';
}

static int eh_parte_ident(char c) {
    return eh_inicio_ident(c) || eh_digito(c);
}

static int eh_nao_ascii(char c) {
    return (unsigned char)c >= 0x80;
}


static char *copiar_lexema(const char *fonte, size_t inicio, size_t fim) {
    size_t tamanho = fim - inicio;
    char *s = malloc(tamanho + 1);
    if (s == NULL) {
        return NULL;
    }
    memcpy(s, fonte + inicio, tamanho);
    s[tamanho] = '\0';
    return s;
}

static void emitir(Lexer *lx, TipoToken tipo, size_t inicio, int linha, int coluna) {
    Token t;
    t.tipo   = tipo;
    t.lexema = copiar_lexema(lx->fonte, inicio, lx->pos);
    t.linha  = linha;
    t.coluna = coluna;

    if (t.lexema == NULL || !vetor_adicionar(&lx->tokens, t)) {
        fprintf(stderr, "Memoria insuficiente\n");
        exit(1);
    }
}

static void erro_lexico(Lexer *lx, int linha, int coluna, const char *msg) {
    erros_adicionar(lx->lista_erros, FASE_LEXICA, linha, coluna, "%s", msg);
    lx->erros++;
}

static void erro_trecho(Lexer *lx, int linha, int coluna, size_t inicio, const char *descricao) {
    int tamanho = (int)(lx->pos - inicio);
    if (tamanho > 40) {
        tamanho = 40;
    }
    erros_adicionar(lx->lista_erros, FASE_LEXICA, linha, coluna, "%s '%.*s'",
                    descricao, tamanho, lx->fonte + inicio);
    lx->erros++;
}

static void consumir_palavra(Lexer *lx) {
    while (eh_parte_ident(atual(lx)) || eh_nao_ascii(atual(lx))) {
        avancar(lx);
    }
}


/* 2.1 - Tabela de símbolos inicial: cada identificador distinto */
static void registrar_simbolo(Lexer *lx, const Token *t) {
    SimboloLexico *s = tabela_buscar(&lx->simbolos, t->lexema);
    if (s != NULL) {
        s->ocorrencias++;
        return;
    }

    s = malloc(sizeof(SimboloLexico));
    if (s == NULL) {
        fprintf(stderr, "Memoria insuficiente\n");
        exit(1);
    }
    s->nome = t->lexema;
    s->linha = t->linha;
    s->coluna = t->coluna;
    s->ocorrencias = 1;
    tabela_inserir(&lx->simbolos, t->lexema, s);
}


/* 4.1 e 4.2 - Identificador e palavras reservadas */
static void automato_identificador(Lexer *lx, size_t inicio, int linha, int coluna) {
    avancar(lx);
    while (eh_parte_ident(atual(lx))) {
        avancar(lx);
    }

    if (eh_nao_ascii(atual(lx))) {
        consumir_palavra(lx);
        erro_trecho(lx, linha, coluna, inicio, "acento fora de string ou comentario em");
        return;
    }

    size_t tamanho = lx->pos - inicio;
    for (size_t i = 0; i < QTD_RESERVADAS; i++) {
        const char *p = RESERVADAS[i].palavra;
        if (strlen(p) == tamanho && strncmp(lx->fonte + inicio, p, tamanho) == 0) {
            emitir(lx, RESERVADAS[i].tipo, inicio, linha, coluna);
            return;
        }
    }
    emitir(lx, TK_IDENTIFICADOR, inicio, linha, coluna);
    registrar_simbolo(lx, &lx->tokens.itens[lx->tokens.qtd - 1]);
}

/* 4.3 - Número */
static void automato_numero(Lexer *lx, size_t inicio, int linha, int coluna) {
    while (eh_digito(atual(lx))) {
        avancar(lx);
    }

    if (atual(lx) == '.') {
        avancar(lx);
        if (!eh_digito(atual(lx))) {
            consumir_palavra(lx);
            erro_trecho(lx, linha, coluna, inicio, "numero mal formado");
            return;
        }
        while (eh_digito(atual(lx))) {
            avancar(lx);
        }
    }

    if (eh_inicio_ident(atual(lx)) || eh_nao_ascii(atual(lx))) {
        consumir_palavra(lx);
        erro_trecho(lx, linha, coluna, inicio, "numero seguido de letra");
        return;
    }

    emitir(lx, TK_NUMERO, inicio, linha, coluna);
}

/* 4.4 - String */
static void automato_string(Lexer *lx, size_t inicio, int linha, int coluna) {
    char aspa = atual(lx);
    avancar(lx);

    for (;;) {
        char c = atual(lx);

        if (c == aspa) {
            avancar(lx);
            emitir(lx, TK_STRING, inicio, linha, coluna);
            return;
        }

        if (c == '\n' || c == '\0') {
            erro_trecho(lx, linha, coluna, inicio, "string nao fechada");
            return;
        }

        if (c == '\\') {
            avancar(lx);
            if (atual(lx) == '\n' || atual(lx) == '\0') {
                erro_trecho(lx, linha, coluna, inicio, "string nao fechada");
                return;
            }
        }

        avancar(lx);
    }
}

/* 4.9 - Comentário de linha */
static void automato_comentario_linha(Lexer *lx) {
    avancar(lx);
    avancar(lx);
    while (atual(lx) != '\n' && atual(lx) != '\0') {
        avancar(lx);
    }
}

/* 4.9 - Comentário de bloco */
static void automato_comentario_bloco(Lexer *lx, int linha, int coluna) {
    avancar(lx);
    avancar(lx);

    for (;;) {
        if (atual(lx) == '\0') {
            erro_lexico(lx, linha, coluna, "comentario de bloco sem */");
            return;
        }
        if (atual(lx) == '*' && espiar(lx, 1) == '/') {
            avancar(lx);
            avancar(lx);
            return;
        }
        avancar(lx);
    }
}

/* 4.6 - Atribuição, == e === */
static void automato_igual(Lexer *lx, size_t inicio, int linha, int coluna) {
    avancar(lx);
    if (atual(lx) != '=') {
        emitir(lx, TK_ATRIBUICAO, inicio, linha, coluna);
        return;
    }
    avancar(lx);
    if (atual(lx) != '=') {
        emitir(lx, TK_IGUAL, inicio, linha, coluna);
        return;
    }
    avancar(lx);
    emitir(lx, TK_ESTRITO_IGUAL, inicio, linha, coluna);
}

/* 4.6 - Negação, != e !== */
static void automato_exclamacao(Lexer *lx, size_t inicio, int linha, int coluna) {
    avancar(lx);
    if (atual(lx) != '=') {
        emitir(lx, TK_NAO, inicio, linha, coluna);
        return;
    }
    avancar(lx);
    if (atual(lx) != '=') {
        emitir(lx, TK_DIFERENTE, inicio, linha, coluna);
        return;
    }
    avancar(lx);
    emitir(lx, TK_ESTRITO_DIFERENTE, inicio, linha, coluna);
}

/* 4.6 - < <= > >= */
static void automato_menor_maior(Lexer *lx, size_t inicio, int linha, int coluna,
                                 TipoToken simples, TipoToken com_igual) {
    avancar(lx);
    if (atual(lx) == '=') {
        avancar(lx);
        emitir(lx, com_igual, inicio, linha, coluna);
    } else {
        emitir(lx, simples, inicio, linha, coluna);
    }
}

/* 4.7 - && e || */
static void automato_logico(Lexer *lx, size_t inicio, int linha, int coluna,
                            char simbolo, TipoToken tipo) {
    avancar(lx);
    if (atual(lx) == simbolo) {
        avancar(lx);
        emitir(lx, tipo, inicio, linha, coluna);
    } else {
        erro_trecho(lx, linha, coluna, inicio,
                    simbolo == '&' ? "operador incompleto (use &&)"
                                   : "operador incompleto (use ||)");
    }
}

static void caractere_invalido(Lexer *lx, size_t inicio, int linha, int coluna) {
    char c = atual(lx);

    if (eh_nao_ascii(c)) {
        consumir_palavra(lx);
        erro_trecho(lx, linha, coluna, inicio, "acento fora de string ou comentario em");
        return;
    }

    char msg[64];
    unsigned char u = (unsigned char)c;
    if (u >= 32 && u < 127) {
        snprintf(msg, sizeof msg, "caractere invalido '%c'", c);
    } else {
        snprintf(msg, sizeof msg, "caractere invalido (byte 0x%02X)", u);
    }
    erro_lexico(lx, linha, coluna, msg);
    avancar(lx);
}


void lexer_iniciar(Lexer *lx, const char *fonte, ListaErros *lista_erros) {
    lx->fonte  = fonte;
    lx->pos    = 0;
    lx->linha  = 1;
    lx->coluna = 1;
    lx->erros  = 0;
    lx->lista_erros = lista_erros;
    vetor_iniciar(&lx->tokens);
    tabela_iniciar(&lx->simbolos, 64);
}

void lexer_liberar(Lexer *lx) {
    tabela_liberar(&lx->simbolos, free);
    vetor_liberar(&lx->tokens);
}

int analisar_lexico(Lexer *lx) {
    while (atual(lx) != '\0') {
        char c = atual(lx);

        if (eh_espaco(c)) {
            avancar(lx);
            continue;
        }

        size_t inicio = lx->pos;
        int linha  = lx->linha;
        int coluna = lx->coluna;

        if (eh_inicio_ident(c)) {
            automato_identificador(lx, inicio, linha, coluna);
            continue;
        }
        if (eh_digito(c)) {
            automato_numero(lx, inicio, linha, coluna);
            continue;
        }

        switch (c) {

            case '"':
            case '\'':
                automato_string(lx, inicio, linha, coluna);
                break;

            case '/':
                if (espiar(lx, 1) == '/') {
                    automato_comentario_linha(lx);
                } else if (espiar(lx, 1) == '*') {
                    automato_comentario_bloco(lx, linha, coluna);
                } else {
                    avancar(lx);
                    emitir(lx, TK_DIVIDIDO, inicio, linha, coluna);
                }
                break;
            case '+': avancar(lx); emitir(lx, TK_MAIS,  inicio, linha, coluna); break;
            case '-': avancar(lx); emitir(lx, TK_MENOS, inicio, linha, coluna); break;
            case '*': avancar(lx); emitir(lx, TK_VEZES, inicio, linha, coluna); break;
            case '%': avancar(lx); emitir(lx, TK_RESTO, inicio, linha, coluna); break;

            case '=': automato_igual(lx, inicio, linha, coluna); break;
            case '!': automato_exclamacao(lx, inicio, linha, coluna); break;
            case '<': automato_menor_maior(lx, inicio, linha, coluna, TK_MENOR, TK_MENOR_IGUAL); break;
            case '>': automato_menor_maior(lx, inicio, linha, coluna, TK_MAIOR, TK_MAIOR_IGUAL); break;

            case '&': automato_logico(lx, inicio, linha, coluna, '&', TK_E);  break;
            case '|': automato_logico(lx, inicio, linha, coluna, '|', TK_OU); break;

            case '(': avancar(lx); emitir(lx, TK_ABRE_PAREN,    inicio, linha, coluna); break;
            case ')': avancar(lx); emitir(lx, TK_FECHA_PAREN,   inicio, linha, coluna); break;
            case '{': avancar(lx); emitir(lx, TK_ABRE_CHAVE,    inicio, linha, coluna); break;
            case '}': avancar(lx); emitir(lx, TK_FECHA_CHAVE,   inicio, linha, coluna); break;
            case ';': avancar(lx); emitir(lx, TK_PONTO_VIRGULA, inicio, linha, coluna); break;
            case ',': avancar(lx); emitir(lx, TK_VIRGULA,       inicio, linha, coluna); break;
            case '.': avancar(lx); emitir(lx, TK_PONTO,         inicio, linha, coluna); break;

            default:
                caractere_invalido(lx, inicio, linha, coluna);
                break;
        }
    }

    emitir(lx, TK_FIM, lx->pos, lx->linha, lx->coluna);
    return lx->erros;
}

void imprimir_tokens(const VetorTokens *v) {
    for (size_t i = 0; i < v->qtd; i++) {
        const Token *t = &v->itens[i];
        printf("%3d:%-3d <%s, \"%s\">\n",
               t->linha, t->coluna, nome_token(t->tipo), t->lexema);
    }
}

void imprimir_simbolos_lexicos(const Lexer *lx) {
    size_t qtd = tabela_qtd(&lx->simbolos);
    if (qtd == 0) {
        printf("Nenhum identificador encontrado.\n");
        return;
    }

    printf("%-20s  %-6s  %-6s  %s\n", "Identificador", "Linha", "Coluna", "Ocorrencias");
    printf("--------------------  ------  ------  -----------\n");
    for (size_t i = 0; i < qtd; i++) {
        const SimboloLexico *s = tabela_valor_na_ordem(&lx->simbolos, i);
        printf("%-20s  %-6d  %-6d  %d\n", s->nome, s->linha, s->coluna, s->ocorrencias);
    }
}
