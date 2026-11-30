// Caso de teste 4: erros semanticos (sintaxe correta)
const MAXIMO = 100;
let contador = 0;
let nome = "ana";

// declaracao antes do uso
total = 5;

// redeclaracao no mesmo escopo
let contador = 1;

// compatibilidade de tipos em atribuicao e expressao
contador = "dez";
let r = nome - 2;

// atribuicao a constante
MAXIMO = 50;

function media(a, b) {
    return (a + b) / 2;
}

// aridade e tipos dos argumentos
let m1 = media(4, 6);
let m2 = media(1, 2, 3);
let m3 = media("x", 2);

// escopo de bloco: 'temp' so existe dentro do if
if (contador < MAXIMO) {
    let temp = contador * 2;
    let contador = temp;
}
contador = temp;

// condicao deve ser boolean
while (contador) {
    contador = contador - 1;
}

// break fora de laco e return fora de funcao
break;
return contador;

// chamada de algo que nao e funcao
nome(1);
