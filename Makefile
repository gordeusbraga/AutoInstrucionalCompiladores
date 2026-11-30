CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -pedantic -g
SRC     = src/main.c src/lexer.c src/parser.c src/ast.c src/semantic.c src/tabela.c src/erros.c
OBJ     = $(SRC:src/%.c=build/%.o)
BIN     = compilador
TESTES  = $(wildcard testes/*.js)

.PHONY: all clean test

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

build/%.o: src/%.c src/*.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build:
	mkdir -p build

test: $(BIN)
	@for f in $(TESTES); do \
		echo ""; \
		echo "########## $$f ##########"; \
		./$(BIN) $$f; \
	done; true

clean:
	rm -rf build $(BIN)
