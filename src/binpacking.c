#include "includes/binpacking.h"

#include <stdbool.h>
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

    bool valores_diferentes = primeiro->entrada.valor != segundo->entrada.valor;
    if (valores_diferentes) {
        bool primeiro_menor = primeiro->entrada.valor < segundo->entrada.valor;
        if (primeiro_menor) {
            return 1;
        }
        return -1;
    }
    return primeiro->indice_original - segundo->indice_original;
}

void liberarEmpacotamento(Empacotamento* empacotamento) {
    bool empacotamento_invalido = empacotamento == NULL;
    if (empacotamento_invalido) {
        return;
    }

    bool ha_caixas = empacotamento->caixas != NULL;
    if (ha_caixas) {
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
    bool resultado_invalido = resultado == NULL;
    if (resultado_invalido) {
        return EMPACOTAMENTO_ENTRADA_INVALIDA;
    }
    *resultado = NULL;

    bool entrada_invalida = itens == NULL || capacidade_caixa <= 0;
    if (entrada_invalida) {
        return EMPACOTAMENTO_ENTRADA_INVALIDA;
    }
    for (int i = 0; i < itens->tamanho; i++) {
        bool item_invalido = itens->entradas[i].nome == NULL ||
                             itens->entradas[i].valor <= 0 ||
                             itens->entradas[i].valor > capacidade_caixa;
        if (item_invalido) {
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
    bool tem_itens = itens->tamanho > 0;
    if (tem_itens) {
        ordenado = malloc((size_t)itens->tamanho * sizeof(EntradaOrdenavel));
        empacotamento->caixas = calloc((size_t)itens->tamanho, sizeof(MapaVetor*));
        empacotamento->cargas = calloc((size_t)itens->tamanho, sizeof(int));
        bool falha_alocacao = ordenado == NULL || empacotamento->caixas == NULL ||
                              empacotamento->cargas == NULL;
        if (falha_alocacao) {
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

        bool precisa_criar_caixa = indice_caixa == empacotamento->tamanho;
        if (precisa_criar_caixa) {
            empacotamento->caixas[empacotamento->tamanho] = criarMapaVetor();
            bool falha_criacao = empacotamento->caixas[empacotamento->tamanho] == NULL;
            if (falha_criacao) {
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
        bool falha_insercao = caixa->tamanho != tamanho_anterior + 1;
        if (falha_insercao) {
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
