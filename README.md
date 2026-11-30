# Compilador para um subconjunto de JavaScript

Trabalho da disciplina de **Compiladores** (Ciência da Computação) — Profª Amanda Danielle Lima de Oliveira.

**Integrantes**
- David Henrique de Assis Carvalho
- Matheus Braga Carraro Pedrosa
- Miguel Silva Pinheiro

O programa, escrito em C99, lê um arquivo `.js` e executa as três primeiras fases de um compilador:

1. **Análise léxica**: lista de tokens, tabela de símbolos inicial e erros léxicos com linha e coluna.
2. **Análise sintática**: parser descendente recursivo (LL(1)) que monta a árvore sintática abstrata (AST).
3. **Análise semântica**: percorre a AST com uma pilha de escopos e emite erros semânticos.

No final, imprime a tabela de símbolos, a tabela de erros e a AST indentada.

## Compilação

Requisitos: `gcc` (ou `clang`) e `make`.

```sh
make            # gera o executável ./compilador
make clean      # remove os arquivos gerados
```

## Execução

O arquivo-fonte é passado por argumento de linha de comando:

```sh
./compilador testes/1_valido.js
make test       # roda todos os arquivos da pasta testes/
```

O código de saída é `0` quando o programa é válido e `1` quando há erros.

**No Eclipse:** em *Run → Run Configurations → AAI → Arguments*, coloque `testes/1_valido.js` em *Program arguments*. O diretório de trabalho padrão já é a pasta do projeto.

## Estrutura

| Arquivo | Conteúdo |
|---|---|
| `src/main.c` | Lê o arquivo, chama as três fases e imprime os resultados |
| `src/lexer.c/.h` | Analisador léxico (autômatos escritos à mão, sem Lex/Flex) |
| `src/parser.c/.h` | Analisador sintático descendente recursivo |
| `src/ast.c/.h` | Nós da AST, construção, impressão e liberação |
| `src/semantic.c/.h` | Analisador semântico, escopos e tabela de símbolos |
| `src/tabela.c/.h` | Tabela hash própria (encadeamento, função djb2) |
| `src/erros.c/.h` | Tabela de erros das três fases |
| `testes/` | Casos de teste da demonstração |

## Subconjunto aceito

- Declarações com `let`, `const` e `function`
- Comandos `if`/`else`, `while`, `break` e `return`
- Números inteiros e decimais, strings com aspas simples ou duplas, `true`, `false` e `null`
- Operadores aritméticos (`+ - * / %`), relacionais (`== === != !== < <= > >=`), lógicos (`&& || !`) e atribuição (`=`)
- Chamadas de função e acesso a propriedade (`console.log(x)`)
- Comentários `//` e `/* */`

Ficam de fora: `var`, `for`, `++`, arrays, objetos literais, classes, arrow functions, template literals e expressões regulares literais.

## Gramática (EBNF)

```
programa       = { declaracao } FIM ;
declaracao     = decl_var | decl_funcao | comando ;
decl_var       = ( "let" | "const" ) IDENT [ "=" expressao ] ";" ;
decl_funcao    = "function" IDENT "(" [ IDENT { "," IDENT } ] ")" bloco ;
comando        = bloco | cmd_if | cmd_while | cmd_return | cmd_break | expressao ";" ;
bloco          = "{" { declaracao } "}" ;
cmd_if         = "if" "(" expressao ")" comando [ "else" comando ] ;
cmd_while      = "while" "(" expressao ")" comando ;
cmd_return     = "return" [ expressao ] ";" ;
cmd_break      = "break" ";" ;

expressao      = atribuicao ;
atribuicao     = ou [ "=" atribuicao ] ;
ou             = e { "||" e } ;
e              = igualdade { "&&" igualdade } ;
igualdade      = relacional { ( "==" | "!=" | "===" | "!==" ) relacional } ;
relacional     = aditiva { ( "<" | "<=" | ">" | ">=" ) aditiva } ;
aditiva        = multiplicativa { ( "+" | "-" ) multiplicativa } ;
multiplicativa = unaria { ( "*" | "/" | "%" ) unaria } ;
unaria         = ( "!" | "-" ) unaria | posfixa ;
posfixa        = primaria { "(" [ expressao { "," expressao } ] ")" | "." IDENT } ;
primaria       = NUMERO | STRING | "true" | "false" | "null" | IDENT | "(" expressao ")" ;
```

A precedência dos operadores fica codificada nos níveis da gramática, do `||` (menor precedência) até a `primaria`. Na regra `atribuicao`, o lado esquerdo precisa ser um identificador, e o parser verifica isso ao encontrar o `=`.

## Decisões de projeto

- **Por que LL (descendente recursivo):** a gramática não tem recursão à esquerda e cada regra é escolhida olhando um único token (LL(1)). Isso dá uma função em C por regra, o que deixa o código fácil de ler e de relacionar com a gramática, e permite montar a AST diretamente durante a análise.
- **Recuperação de erros sintáticos:** modo pânico. Depois de um erro, os tokens são descartados até um `;`, um `}` ou o início de um novo comando. Erros seguintes são ignorados até a recuperação, para evitar mensagens em cascata.
- **Encadeamento das fases:** o sintático só roda se o léxico não tiver erros, e o semântico só roda se o sintático não tiver erros, porque com tokens ou árvore incompletos as fases seguintes gerariam erros falsos.
- **Tabela de símbolos:**
  - O léxico gera a tabela inicial: cada identificador distinto, onde aparece pela primeira vez e quantas vezes ocorre.
  - O semântico gera a tabela completa: nome, categoria, tipo, escopo, nível e linha.
  - As duas usam a tabela hash de `tabela.c`. Cada escopo é uma tabela hash, e os escopos formam uma pilha encadeada.

### Regras de tipo

JavaScript não declara tipos, então o grupo adotou estas regras:

- A variável recebe o tipo do valor da declaração (`let x = 3` → `number`). Sem valor, ela fica `desconhecido` e assume o tipo da primeira atribuição.
- Atribuir um valor de outro tipo é erro. `null` pode ser atribuído a qualquer variável.
- `- * / %` exigem `number`. O `+` aceita `number + number` ou concatenação quando um dos lados é `string`.
- `< <= > >=` exigem dois `number` ou duas `string`. `&&`, `||`, `!` e as condições de `if`/`while` exigem `boolean`.
- Parâmetros começam como `desconhecido`. O primeiro argumento com tipo conhecido define o tipo do parâmetro, e as chamadas seguintes são verificadas contra ele. O número de argumentos sempre precisa ser igual ao de parâmetros.
- `desconhecido` é compatível com qualquer tipo.

### Verificações semânticas

- Uso de variável ou função não declarada
- Redeclaração no mesmo escopo (parâmetros e corpo da função compartilham o escopo, como no JavaScript)
- Escopos aninhados: blocos `{ }` e funções criam escopos novos, e uma variável de bloco não existe fora dele
- Tipos em atribuições, expressões e condições
- Aridade e tipos dos argumentos em chamadas
- Atribuição a `const`, `break` fora de `while`, `return` fora de função e chamada de algo que não é função
- Funções podem ser chamadas antes da declaração (*hoisting*, como no JavaScript)

## Casos de teste

| Arquivo | Esperado |
|---|---|
| `testes/1_valido.js` | Programa válido, sem erros |
| `testes/2_erro_lexico.js` | 8 erros léxicos (caractere inválido, string e comentário não fechados, `12a`, `3.`, acento, `&` e `|` sozinhos) |
| `testes/3_erro_sintatico.js` | 7 erros sintáticos, com recuperação entre eles |
| `testes/4_erro_semantico.js` | 12 erros semânticos cobrindo todas as verificações |

## Limitações

- Os tipos são inferidos de forma simples: não há análise de fluxo, então a variável assume o tipo da primeira atribuição mesmo que ela aconteça dentro de um `if`.
- O tipo de retorno de uma função vem do primeiro `return` com tipo conhecido. Se a função depende só dos parâmetros (como `return a + b`), o retorno fica `desconhecido`.
- Acesso a propriedade (`obj.prop`) só verifica se o objeto foi declarado. O resultado é `desconhecido`. `console` é o único objeto nativo pré-declarado.
- Expressões aninhadas muito profundamente (milhares de níveis) podem estourar a pilha, por ser um parser recursivo.
