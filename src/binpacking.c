#include "includes/binpacking.h"

#include <stdlib.h>

typedef struct EntradaOrdenavel {
    Entrada entrada;
    int indice_original;
} EntradaOrdenavel;

// aqui a ordenacao coloca o item mais pesado primeiro. isso deixa o algoritmo
// tentar encaixar os pesos maiores antes dos menores, que e a ideia do first fit decreasing.
static int compararEntradasDecrescente(const void* esquerda, const void* direita) {
    const EntradaOrdenavel* primeiro = esquerda;
    const EntradaOrdenavel* segundo = direita;

    if (primeiro->entrada.valor != segundo->entrada.valor) {
        return primeiro->entrada.valor < segundo->entrada.valor ? 1 : -1;
    }
    return primeiro->indice_original - segundo->indice_original;
}

void liberarEmpacotamento(Empacotamento* empacotamento) {
    if (empacotamento == NULL) {
        return;
    }

    if (empacotamento->caixas != NULL) {
        for (int i = 0; i < empacotamento->tamanho; i++) {
            liberarMapaVetor(empacotamento->caixas[i]);
        }
    }
    free(empacotamento->caixas);
    free(empacotamento->cargas);
    free(empacotamento);
}

// a estrategia e ordenar os itens, depois tentar colocar cada um numa caixa que
// ainda tenha espaco. se a caixa nao cabe, cria outra e continua. bem simples,
// mas funciona na pratica.
StatusEmpacotamento primeiroAjusteDecrescente(const MapaVetor* itens,
                                             int capacidade_caixa,
                                             Empacotamento** resultado) {
    if (resultado == NULL) {
        return EMPACOTAMENTO_ENTRADA_INVALIDA;
    }
    *resultado = NULL;

    if (itens == NULL || capacidade_caixa <= 0) {
        return EMPACOTAMENTO_ENTRADA_INVALIDA;
    }
    for (int i = 0; i < itens->tamanho; i++) {
        if (itens->entradas[i].nome == NULL || itens->entradas[i].valor <= 0 ||
            itens->entradas[i].valor > capacidade_caixa) {
            return EMPACOTAMENTO_ENTRADA_INVALIDA;
        }
    }

    Empacotamento* empacotamento = malloc(sizeof(Empacotamento));
    if (empacotamento == NULL) {
        return EMPACOTAMENTO_ERRO_ALOCACAO;
    }
    empacotamento->caixas = NULL;
    empacotamento->cargas = NULL;
    empacotamento->tamanho = 0;
    empacotamento->capacidade_caixa = capacidade_caixa;

    EntradaOrdenavel* ordenado = NULL;
    if (itens->tamanho > 0) {
        ordenado = malloc((size_t)itens->tamanho * sizeof(EntradaOrdenavel));
        empacotamento->caixas = calloc((size_t)itens->tamanho, sizeof(MapaVetor*));
        empacotamento->cargas = calloc((size_t)itens->tamanho, sizeof(int));
        if (ordenado == NULL || empacotamento->caixas == NULL ||
            empacotamento->cargas == NULL) {
            free(ordenado);
            liberarEmpacotamento(empacotamento);
            return EMPACOTAMENTO_ERRO_ALOCACAO;
        }

        for (int i = 0; i < itens->tamanho; i++) {
            ordenado[i] = (EntradaOrdenavel){
                .entrada = itens->entradas[i],
                .indice_original = i
            };
        }
        qsort(ordenado, (size_t)itens->tamanho, sizeof(EntradaOrdenavel),
              compararEntradasDecrescente);
    }

    for (int i = 0; i < itens->tamanho; i++) {
        // procura a primeira caixa que ainda tem espaco suficiente para esse item.
        // se nao achar, abre uma caixa nova e manda o item la.
        int indice_caixa = 0;
        while (indice_caixa < empacotamento->tamanho &&
               ordenado[i].entrada.valor >
                   capacidade_caixa - empacotamento->cargas[indice_caixa]) {
            indice_caixa++;
        }

        if (indice_caixa == empacotamento->tamanho) {
            empacotamento->caixas[empacotamento->tamanho] = criarMapaVetor();
            if (empacotamento->caixas[empacotamento->tamanho] == NULL) {
                free(ordenado);
                liberarEmpacotamento(empacotamento);
                return EMPACOTAMENTO_ERRO_ALOCACAO;
            }
            empacotamento->tamanho++;
        }

        MapaVetor* caixa = empacotamento->caixas[indice_caixa];
        int tamanho_anterior = caixa->tamanho;
        adicionarEntradaMapaVetor(caixa, ordenado[i].entrada.nome,
                                 ordenado[i].entrada.valor);
        if (caixa->tamanho != tamanho_anterior + 1) {
            free(ordenado);
            liberarEmpacotamento(empacotamento);
            return EMPACOTAMENTO_ERRO_ALOCACAO;
        }
        empacotamento->cargas[indice_caixa] += ordenado[i].entrada.valor;
    }

    free(ordenado);
    *resultado = empacotamento;
    return EMPACOTAMENTO_SUCESSO;
}
