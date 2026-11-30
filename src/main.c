/*
 ============================================================================
 Name        : main.c
 Description : Compilador para um subconjunto de JavaScript
               (análise léxica, sintática e semântica)
 Disciplina  : Compiladores - Profª Amanda Danielle Lima de Oliveira
 Integrantes : David Henrique de Assis Carvalho
               Matheus Braga Carraro Pedrosa
               Miguel Silva Pinheiro
 ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include "erros.h"
#include "lexer.h"
#include "parser.h"
#include "ast.h"
#include "semantic.h"


char *ler_arquivo(const char *caminho) {

	FILE *arquivo = fopen(caminho, "rb");
	if (arquivo == NULL) {
		perror(caminho);
		return NULL;
	}

	if (fseek(arquivo, 0, SEEK_END) != 0) {        // Ir para o fim do arquivo
		perror("Erro ao percorrer o arquivo");
		fclose(arquivo);
		return NULL;
	}

	long tamanho = ftell(arquivo);                // Descobrir tamanho
	if (tamanho < 0) {
		perror("Erro ao obter o tamanho do arquivo");
		fclose(arquivo);
		return NULL;
	}

	rewind(arquivo);                              // Voltar ao inicio
	char *buffer = (char *) malloc((size_t)tamanho + 1);
	if (buffer == NULL) {
		fprintf(stderr, "Memoria insuficiente\n");
		fclose(arquivo);
		return NULL;
	}

	size_t lidos = fread(buffer, 1, (size_t)tamanho, arquivo);
	fclose(arquivo);

	if (lidos != (size_t)tamanho) {
		fprintf(stderr, "Erro ao ler o arquivo: %s\n", caminho);
		free(buffer);
		return NULL;
	}

	buffer[tamanho] = '\0';
	return buffer;
}


static void titulo(const char *texto) {
	printf("\n==================== %s ====================\n\n", texto);
}


int main(int argc, char *argv[]) {
	setbuf(stdout, NULL);

	if (argc < 2) {
		fprintf(stderr, "Uso: %s <arquivo.js>\n", argv[0]);
		return 2;
	}

	const char *caminho = argv[1];
	char *codigo = ler_arquivo(caminho);
	if (codigo == NULL) {
		return 1;
	}

	printf("Arquivo: %s\n", caminho);

	ListaErros erros;
	erros_iniciar(&erros);

	/* 1. Análise léxica */
	Lexer lx;
	lexer_iniciar(&lx, codigo, &erros);
	int erros_lexicos = analisar_lexico(&lx);

	titulo("TOKENS");
	imprimir_tokens(&lx.tokens);
	printf("\n%zu tokens\n", lx.tokens.qtd);

	titulo("TABELA DE SIMBOLOS INICIAL (LEXICO)");
	imprimir_simbolos_lexicos(&lx);

	/* 2. Análise sintática (só se o léxico não teve erros) */
	No *ast = NULL;
	int erros_sintaticos = 0;
	if (erros_lexicos == 0) {
		Parser parser;
		ast = analisar_sintatico(&parser, &lx.tokens, &erros);
		erros_sintaticos = parser.erros;

		if (erros_sintaticos == 0) {
			titulo("ARVORE SINTATICA ABSTRATA (AST)");
			ast_imprimir(ast);
		}
	}

	/* 3. Análise semântica (só se a sintática não teve erros) */
	Semantico sem = { 0 };
	int erros_semanticos = 0;
	if (ast != NULL && erros_sintaticos == 0) {
		erros_semanticos = analisar_semantico(&sem, ast, &erros);

		titulo("TABELA DE SIMBOLOS (SEMANTICO)");
		imprimir_tabela_simbolos(&sem);
	}

	titulo("TABELA DE ERROS");
	erros_imprimir(&erros);

	titulo("RESULTADO");
	printf("Lexico:    %s\n", erros_lexicos ? "com erros" : "ok");
	printf("Sintatico: %s\n", erros_lexicos ? "nao executado" : (erros_sintaticos ? "com erros" : "ok"));
	printf("Semantico: %s\n", (erros_lexicos || erros_sintaticos) ? "nao executado"
	                                                              : (erros_semanticos ? "com erros" : "ok"));

	int total = (int)erros.qtd;
	if (total == 0) {
		printf("\nPrograma valido.\n");
	} else {
		printf("\n%d erro(s) encontrado(s).\n", total);
	}

	semantico_liberar(&sem);
	ast_liberar(ast);
	lexer_liberar(&lx);
	erros_liberar(&erros);
	free(codigo);
	return total > 0 ? 1 : 0;
}
