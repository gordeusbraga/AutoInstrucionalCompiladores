// Caso de teste 1: programa valido (nenhum erro esperado)
/* Usa declaracoes, atribuicoes, expressoes aritmeticas e
   relacionais, if/else, while, funcoes e chamadas. */

const LIMITE = 10;
const PI = 3.14;
let total = 0;
let nome = "compilador";
let ativo = true;
let resultado;

function soma(a, b) {
    return a + b;
}

function area(raio) {
    return PI * raio * raio;
}

function classifica(valor) {
    if (valor >= 5 && valor <= 100) {
        return "medio";
    } else {
        return "baixo";
    }
}

let contador = 0;
while (contador < LIMITE) {
    total = soma(total, contador);
    contador = contador + 1;

    if (total > 20 || !ativo) {
        break;
    }
}

resultado = area(2.5);
let mensagem = nome + " calculou " + total;
let faixa = classifica(total);

if (resultado !== 0 && faixa == "medio") {
    let interno = resultado % 2;
    console.log(mensagem, interno);
}
