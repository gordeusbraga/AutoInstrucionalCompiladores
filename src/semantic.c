/*
 * Análise semântica: percorre a AST com uma pilha de escopos
 * (cada escopo é uma tabela hash) e verifica:
 *   - declaração antes do uso
 *   - redeclaração no mesmo escopo
 *   - escopos aninhados (função e blocos)
 *   - compatibilidade de tipos em atribuições e expressões
 *   - aridade e tipos dos argumentos nas chamadas de função
 *   - atribuição a const, break fora de laço, return fora de função
 *
 * Regras de tipo (JavaScript não declara tipos):
 *   - a variável recebe o tipo do valor da declaração (let x = 3 -> number);
 *     sem valor, fica "desconhecido" e recebe o tipo na primeira atribuição;
 *   - parâmetros começam "desconhecido"; o primeiro argumento com tipo
 *     conhecido define o tipo do parâmetro, e as chamadas seguintes são
 *     verificadas contra ele;
 *   - "desconhecido" é compatível com qualquer tipo; null pode ser atribuído
 *     a qualquer variável.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "semantic.h"


static void visitar_comando(Semantico *s, const No *no);
static void visitar_lista(Semantico *s, const No *lista);
static Tipo tipo_expressao(Semantico *s, const No *no);


static const char *nome_tipo(Tipo t) {
    switch (t) {
        case TIPO_NUMERO:   return "number";
        case TIPO_STRING:   return "string";
        case TIPO_BOOLEANO: return "boolean";
        case TIPO_NULO:     return "null";
        case TIPO_FUNCAO:   return "function";
        case TIPO_OBJETO:   return "object";
        default:            return "desconhecido";
    }
}

static const char *nome_categoria(Categoria c) {
    switch (c) {
        case CAT_VARIAVEL:  return "variavel";
        case CAT_CONSTANTE: return "constante";
        case CAT_FUNCAO:    return "funcao";
        case CAT_PARAMETRO: return "parametro";
        default:            return "nativo";
    }
}

static void *alocar(size_t tamanho) {
    void *p = calloc(1, tamanho);
    if (p == NULL) {
        fprintf(stderr, "Memoria insuficiente\n");
        exit(1);
    }
    return p;
}

static char *copiar(const char *texto) {
    char *c = alocar(strlen(texto) + 1);
    strcpy(c, texto);
    return c;
}

#define erro_semantico(s, no, ...)                                              \
    do {                                                                        \
        erros_adicionar((s)->lista_erros, FASE_SEMANTICA, (no)->linha,          \
                        (no)->coluna, __VA_ARGS__);                             \
        (s)->erros++;                                                           \
    } while (0)


/* ----------------------------- Escopos ------------------------------ */

static void abrir_escopo(Semantico *s, const char *nome) {
    Escopo *e = alocar(sizeof(Escopo));
    tabela_iniciar(&e->tabela, 31);
    e->pai = s->atual;
    e->nivel = (s->atual == NULL) ? 0 : s->atual->nivel + 1;
    e->nome = copiar(nome);
    s->atual = e;
}

static void fechar_escopo(Semantico *s) {
    Escopo *e = s->atual;
    s->atual = e->pai;
    tabela_liberar(&e->tabela, NULL);   /* os símbolos ficam no registro */
    free(e->nome);
    free(e);
}

static Simbolo *buscar(const Semantico *s, const char *nome) {
    for (const Escopo *e = s->atual; e != NULL; e = e->pai) {
        Simbolo *sim = tabela_buscar(&e->tabela, nome);
        if (sim != NULL) {
            return sim;
        }
    }
    return NULL;
}

/* Declara no escopo atual. Devolve NULL (e gera erro) se já existe. */
static Simbolo *declarar(Semantico *s, const No *no, const char *nome, Categoria cat, Tipo tipo) {

    Simbolo *existente = tabela_buscar(&s->atual->tabela, nome);
    if (existente != NULL) {
        erro_semantico(s, no, "'%s' ja foi declarado neste escopo (linha %d)", nome, existente->linha);
        return NULL;
    }

    Simbolo *sim = alocar(sizeof(Simbolo));
    sim->nome = copiar(nome);
    sim->categoria = cat;
    sim->tipo = tipo;
    sim->linha = no->linha;
    sim->coluna = no->coluna;
    sim->nivel = s->atual->nivel;
    sim->escopo = copiar(s->atual->nome);
    sim->retorno = TIPO_DESCONHECIDO;

    tabela_inserir(&s->atual->tabela, nome, sim);

    if (s->qtd == s->cap) {
        size_t nova_cap = (s->cap == 0) ? 16 : s->cap * 2;
        Simbolo **novo = realloc(s->registro, nova_cap * sizeof(Simbolo *));
        if (novo == NULL) {
            fprintf(stderr, "Memoria insuficiente\n");
            exit(1);
        }
        s->registro = novo;
        s->cap = nova_cap;
    }
    s->registro[s->qtd++] = sim;
    return sim;
}


/* --------------------------- Expressões ----------------------------- */

static int eh_numerico(Tipo t) {
    return t == TIPO_NUMERO || t == TIPO_DESCONHECIDO;
}

static int eh_textual(Tipo t) {
    return t == TIPO_STRING || t == TIPO_DESCONHECIDO;
}

static int eh_logico(Tipo t) {
    return t == TIPO_BOOLEANO || t == TIPO_DESCONHECIDO;
}

static void erro_operandos(Semantico *s, const No *no, Tipo a, Tipo b) {
    erro_semantico(s, no, "operador '%s' nao pode ser aplicado a %s e %s",
                   no->texto, nome_tipo(a), nome_tipo(b));
}

static Tipo tipo_binario(Semantico *s, const No *no) {

    Tipo a = tipo_expressao(s, ast_filho(no, 0));
    Tipo b = tipo_expressao(s, ast_filho(no, 1));

    switch (no->operador) {
        case TK_MAIS:
            if (a == TIPO_STRING || b == TIPO_STRING) {
                if ((eh_numerico(a) || eh_textual(a)) && (eh_numerico(b) || eh_textual(b))) {
                    return TIPO_STRING;
                }
                erro_operandos(s, no, a, b);
                return TIPO_STRING;
            }
            if (eh_numerico(a) && eh_numerico(b)) {
                return (a == TIPO_NUMERO && b == TIPO_NUMERO) ? TIPO_NUMERO : TIPO_DESCONHECIDO;
            }
            erro_operandos(s, no, a, b);
            return TIPO_DESCONHECIDO;

        case TK_MENOS:
        case TK_VEZES:
        case TK_DIVIDIDO:
        case TK_RESTO:
            if (!eh_numerico(a) || !eh_numerico(b)) {
                erro_operandos(s, no, a, b);
            }
            return TIPO_NUMERO;

        case TK_MENOR:
        case TK_MENOR_IGUAL:
        case TK_MAIOR:
        case TK_MAIOR_IGUAL:
            if (!(eh_numerico(a) && eh_numerico(b)) && !(eh_textual(a) && eh_textual(b))) {
                erro_operandos(s, no, a, b);
            }
            return TIPO_BOOLEANO;

        case TK_E:
        case TK_OU:
            if (!eh_logico(a) || !eh_logico(b)) {
                erro_operandos(s, no, a, b);
            }
            return TIPO_BOOLEANO;

        default:    /* == != === !== */
            return TIPO_BOOLEANO;
    }
}

static Tipo tipo_unario(Semantico *s, const No *no) {

    Tipo t = tipo_expressao(s, ast_filho(no, 0));

    if (no->operador == TK_NAO) {
        if (!eh_logico(t)) {
            erro_semantico(s, no, "operador '!' espera boolean, recebeu %s", nome_tipo(t));
        }
        return TIPO_BOOLEANO;
    }

    if (!eh_numerico(t)) {
        erro_semantico(s, no, "operador '-' espera number, recebeu %s", nome_tipo(t));
    }
    return TIPO_NUMERO;
}

static Tipo tipo_identificador(Semantico *s, const No *no) {

    Simbolo *sim = buscar(s, no->texto);
    if (sim == NULL) {
        erro_semantico(s, no, "'%s' nao foi declarado (declare antes de usar)", no->texto);
        return TIPO_DESCONHECIDO;
    }
    return (sim->categoria == CAT_FUNCAO) ? TIPO_FUNCAO : sim->tipo;
}

static Tipo tipo_atribuicao(Semantico *s, const No *no) {

    Tipo valor = tipo_expressao(s, ast_filho(no, 0));
    Simbolo *sim = buscar(s, no->texto);

    if (sim == NULL) {
        erro_semantico(s, no, "'%s' nao foi declarado (declare antes de usar)", no->texto);
        return valor;
    }

    if (sim->categoria == CAT_CONSTANTE) {
        erro_semantico(s, no, "'%s' e constante e nao pode receber outro valor", no->texto);
        return valor;
    }

    if (sim->categoria == CAT_FUNCAO || sim->categoria == CAT_NATIVO) {
        erro_semantico(s, no, "'%s' e uma %s e nao pode receber valor",
                       no->texto, nome_categoria(sim->categoria));
        return valor;
    }

    if (sim->tipo == TIPO_DESCONHECIDO) {
        if (valor != TIPO_NULO) {
            sim->tipo = valor;
        }
    } else if (valor != TIPO_DESCONHECIDO && valor != TIPO_NULO && valor != sim->tipo) {
        erro_semantico(s, no, "tipo incompativel: '%s' e %s e recebeu %s",
                       no->texto, nome_tipo(sim->tipo), nome_tipo(valor));
    }
    return valor;
}

/* O primeiro argumento com tipo conhecido define o tipo do parâmetro;
 * as chamadas seguintes são verificadas contra ele. */
static void verificar_argumentos(Semantico *s, const No *chamada, Simbolo *f, const Tipo *args) {
    for (int i = 0; i < f->num_params; i++) {
        Tipo esperado = f->tipos_params[i];

        if (args[i] == TIPO_DESCONHECIDO || args[i] == TIPO_NULO) {
            continue;
        }
        if (esperado == TIPO_DESCONHECIDO) {
            f->tipos_params[i] = args[i];
            if (f->params[i] != NULL && f->params[i]->tipo == TIPO_DESCONHECIDO) {
                f->params[i]->tipo = args[i];
            }
        } else if (args[i] != esperado) {
            erro_semantico(s, ast_filho(chamada, (size_t)i + 1),
                           "argumento %d de '%s': esperado %s, recebido %s",
                           i + 1, f->nome, nome_tipo(esperado), nome_tipo(args[i]));
        }
    }
}

static Tipo tipo_chamada(Semantico *s, const No *no) {

    const No *alvo = ast_filho(no, 0);
    int num_args = (int)no->qtd_filhos - 1;

    Tipo *args = alocar((num_args > 0 ? num_args : 1) * sizeof(Tipo));
    for (int i = 0; i < num_args; i++) {
        args[i] = tipo_expressao(s, ast_filho(no, (size_t)i + 1));
    }

    Tipo resultado = TIPO_DESCONHECIDO;

    if (alvo->tipo != NO_IDENTIFICADOR) {
        Tipo t = tipo_expressao(s, alvo);
        if (t != TIPO_DESCONHECIDO && t != TIPO_FUNCAO) {
            erro_semantico(s, no, "a expressao chamada nao e uma funcao (%s)", nome_tipo(t));
        }
        free(args);
        return resultado;
    }

    Simbolo *f = buscar(s, alvo->texto);

    if (f == NULL) {
        erro_semantico(s, alvo, "funcao '%s' nao foi declarada", alvo->texto);

    } else if (f->categoria == CAT_FUNCAO) {

        if (num_args != f->num_params) {
            erro_semantico(s, no, "funcao '%s' espera %d argumento(s), recebeu %d",
                           f->nome, f->num_params, num_args);
        } else {
            verificar_argumentos(s, no, f, args);
        }
        resultado = f->retorno;

    } else if (f->tipo != TIPO_DESCONHECIDO && f->tipo != TIPO_FUNCAO && f->tipo != TIPO_OBJETO) {
        erro_semantico(s, alvo, "'%s' nao e uma funcao (e %s)", f->nome, nome_tipo(f->tipo));
    }

    free(args);
    return resultado;
}

static Tipo tipo_membro(Semantico *s, const No *no) {
    Tipo objeto = tipo_expressao(s, ast_filho(no, 0));
    if (objeto == TIPO_NULO) {
        erro_semantico(s, no, "nao e possivel acessar '.%s' de null", no->texto);
    }
    return TIPO_DESCONHECIDO;
}

static Tipo tipo_expressao(Semantico *s, const No *no) {

    if (no == NULL) {
        return TIPO_DESCONHECIDO;
    }

    switch (no->tipo) {
        case NO_NUMERO:        return TIPO_NUMERO;
        case NO_STRING:        return TIPO_STRING;
        case NO_BOOLEANO:      return TIPO_BOOLEANO;
        case NO_NULO:          return TIPO_NULO;
        case NO_IDENTIFICADOR: return tipo_identificador(s, no);
        case NO_ATRIBUICAO:    return tipo_atribuicao(s, no);
        case NO_BINARIO:       return tipo_binario(s, no);
        case NO_UNARIO:        return tipo_unario(s, no);
        case NO_CHAMADA:       return tipo_chamada(s, no);
        case NO_MEMBRO:        return tipo_membro(s, no);
        default:               return TIPO_DESCONHECIDO;
    }
}


/* ----------------------------- Comandos ----------------------------- */

static void verificar_condicao(Semantico *s, const No *cond, const char *comando) {
    Tipo t = tipo_expressao(s, cond);
    if (cond != NULL && !eh_logico(t)) {
        erro_semantico(s, cond, "condicao do %s deve ser boolean, recebeu %s", comando, nome_tipo(t));
    }
}

/* Funções podem ser chamadas antes da declaração (hoisting do JS):
 * por isso são declaradas antes de percorrer os comandos do bloco. */
static void icar_funcoes(Semantico *s, const No *lista) {

    for (size_t i = 0; i < lista->qtd_filhos; i++) {
        const No *no = lista->filhos[i];
        if (no == NULL || no->tipo != NO_DECL_FUNCAO) {
            continue;
        }

        Simbolo *f = declarar(s, no, no->texto, CAT_FUNCAO, TIPO_FUNCAO);
        if (f == NULL) {
            continue;
        }

        const No *params = ast_filho(no, 0);
        f->num_params = (int)params->qtd_filhos;
        f->tipos_params = alocar((f->num_params > 0 ? f->num_params : 1) * sizeof(Tipo));
        f->params = alocar((f->num_params > 0 ? f->num_params : 1) * sizeof(Simbolo *));
    }
}

static void visitar_funcao(Semantico *s, const No *no) {

    Simbolo *f = tabela_buscar(&s->atual->tabela, no->texto);
    if (f != NULL && f->categoria != CAT_FUNCAO) {
        f = NULL;
    }

    char nome_escopo[96];
    snprintf(nome_escopo, sizeof nome_escopo, "funcao %s", no->texto);
    abrir_escopo(s, nome_escopo);

    const No *params = ast_filho(no, 0);
    for (size_t i = 0; i < params->qtd_filhos; i++) {
        const No *p = params->filhos[i];
        int do_simbolo = (f != NULL && i < (size_t)f->num_params);
        Tipo tipo = do_simbolo ? f->tipos_params[i] : TIPO_DESCONHECIDO;
        Simbolo *sp = declarar(s, p, p->texto, CAT_PARAMETRO, tipo);
        if (do_simbolo) {
            f->params[i] = sp;
        }
    }

    Simbolo *funcao_anterior = s->funcao_atual;
    int loop_anterior = s->dentro_loop;
    s->funcao_atual = f;
    s->dentro_loop = 0;

    visitar_lista(s, ast_filho(no, 1));   /* corpo: mesmo escopo dos parâmetros */

    s->funcao_atual = funcao_anterior;
    s->dentro_loop = loop_anterior;
    fechar_escopo(s);
}

static void visitar_decl_var(Semantico *s, const No *no) {

    /* O valor é analisado antes de declarar: "let x = x;" é erro. */
    const No *valor = ast_filho(no, 0);
    Tipo tipo = (valor != NULL) ? tipo_expressao(s, valor) : TIPO_DESCONHECIDO;

    if (tipo == TIPO_NULO && !no->constante) {
        tipo = TIPO_DESCONHECIDO;
    }

    declarar(s, no, no->texto, no->constante ? CAT_CONSTANTE : CAT_VARIAVEL, tipo);
}

static void visitar_return(Semantico *s, const No *no) {

    const No *valor = ast_filho(no, 0);
    Tipo t = (valor != NULL) ? tipo_expressao(s, valor) : TIPO_DESCONHECIDO;

    if (s->funcao_atual == NULL) {
        erro_semantico(s, no, "return fora de uma funcao");
        return;
    }

    Simbolo *f = s->funcao_atual;
    if (t == TIPO_DESCONHECIDO || t == TIPO_NULO) {
        return;
    }
    if (f->retorno == TIPO_DESCONHECIDO) {
        f->retorno = t;
    } else if (f->retorno != t) {
        erro_semantico(s, no, "funcao '%s' retorna %s aqui, mas antes retornou %s",
                       f->nome, nome_tipo(t), nome_tipo(f->retorno));
    }
}

static void visitar_bloco(Semantico *s, const No *no) {
    char nome_escopo[64];
    snprintf(nome_escopo, sizeof nome_escopo, "bloco (linha %d)", no->linha);
    abrir_escopo(s, nome_escopo);
    visitar_lista(s, no);
    fechar_escopo(s);
}

static void visitar_comando(Semantico *s, const No *no) {

    if (no == NULL) {
        return;
    }

    switch (no->tipo) {
        case NO_DECL_VAR:
            visitar_decl_var(s, no);
            break;

        case NO_DECL_FUNCAO:
            visitar_funcao(s, no);
            break;

        case NO_BLOCO:
            visitar_bloco(s, no);
            break;

        case NO_IF:
            verificar_condicao(s, ast_filho(no, 0), "if");
            visitar_comando(s, ast_filho(no, 1));
            visitar_comando(s, ast_filho(no, 2));
            break;

        case NO_WHILE:
            verificar_condicao(s, ast_filho(no, 0), "while");
            s->dentro_loop++;
            visitar_comando(s, ast_filho(no, 1));
            s->dentro_loop--;
            break;

        case NO_RETURN:
            visitar_return(s, no);
            break;

        case NO_BREAK:
            if (s->dentro_loop == 0) {
                erro_semantico(s, no, "break fora de um laco while");
            }
            break;

        case NO_EXPRESSAO:
            tipo_expressao(s, ast_filho(no, 0));
            break;

        default:
            break;
    }
}

static void visitar_lista(Semantico *s, const No *lista) {
    if (lista == NULL) {
        return;
    }
    icar_funcoes(s, lista);
    for (size_t i = 0; i < lista->qtd_filhos; i++) {
        visitar_comando(s, lista->filhos[i]);
    }
}


/* ------------------------------ Público ----------------------------- */

int analisar_semantico(Semantico *s, const No *programa, ListaErros *lista_erros) {

    s->atual = NULL;
    s->registro = NULL;
    s->qtd = 0;
    s->cap = 0;
    s->erros = 0;
    s->dentro_loop = 0;
    s->funcao_atual = NULL;
    s->lista_erros = lista_erros;

    abrir_escopo(s, "global");

    /* Objeto nativo do ambiente JavaScript */
    No nativo = { .linha = 0, .coluna = 0 };
    declarar(s, &nativo, "console", CAT_NATIVO, TIPO_OBJETO);

    visitar_lista(s, programa);

    fechar_escopo(s);
    return s->erros;
}

/* Ordena por linha de declaração para imprimir na ordem do código. */
static int comparar_linha(const void *a, const void *b) {
    const Simbolo *x = *(const Simbolo *const *)a;
    const Simbolo *y = *(const Simbolo *const *)b;
    if (x->linha != y->linha) {
        return x->linha - y->linha;
    }
    return x->coluna - y->coluna;
}

void imprimir_tabela_simbolos(const Semantico *s) {

    Simbolo **ordem = alocar((s->qtd > 0 ? s->qtd : 1) * sizeof(Simbolo *));
    for (size_t i = 0; i < s->qtd; i++) {
        ordem[i] = s->registro[i];
    }
    qsort(ordem, s->qtd, sizeof(Simbolo *), comparar_linha);

    printf("%-14s  %-10s  %-44s  %-22s  %-5s  %s\n",
           "Nome", "Categoria", "Tipo", "Escopo", "Nivel", "Linha");
    printf("--------------  ----------  --------------------------------------------  "
           "----------------------  -----  -----\n");

    for (size_t i = 0; i < s->qtd; i++) {
        const Simbolo *sim = ordem[i];
        char tipo[128];

        if (sim->categoria == CAT_FUNCAO) {
            int n = snprintf(tipo, sizeof tipo, "function(");
            for (int p = 0; p < sim->num_params && n < (int)sizeof tipo; p++) {
                n += snprintf(tipo + n, sizeof tipo - (size_t)n, "%s%s",
                              p > 0 ? ", " : "", nome_tipo(sim->tipos_params[p]));
            }
            if (n < (int)sizeof tipo) {
                snprintf(tipo + n, sizeof tipo - (size_t)n, ") -> %s", nome_tipo(sim->retorno));
            }
        } else {
            snprintf(tipo, sizeof tipo, "%s", nome_tipo(sim->tipo));
        }

        if (sim->linha > 0) {
            printf("%-14s  %-10s  %-44s  %-22s  %-5d  %d\n", sim->nome, nome_categoria(sim->categoria),
                   tipo, sim->escopo, sim->nivel, sim->linha);
        } else {
            printf("%-14s  %-10s  %-44s  %-22s  %-5d  -\n", sim->nome, nome_categoria(sim->categoria),
                   tipo, sim->escopo, sim->nivel);
        }
    }
    free(ordem);
}

void semantico_liberar(Semantico *s) {
    for (size_t i = 0; i < s->qtd; i++) {
        Simbolo *sim = s->registro[i];
        free(sim->nome);
        free(sim->escopo);
        free(sim->tipos_params);
        free(sim->params);
        free(sim);
    }
    free(s->registro);
    s->registro = NULL;
    s->qtd = 0;
    s->cap = 0;
}
