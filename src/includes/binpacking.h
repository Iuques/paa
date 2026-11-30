#ifndef BINPACKING_H
#define BINPACKING_H

#include "vectormap.h"

typedef struct Empacotamento {
    MapaVetor** caixas;
    int* cargas;
    int tamanho;
    int capacidade_caixa;
} Empacotamento;

typedef enum StatusEmpacotamento {
    EMPACOTAMENTO_SUCESSO,
    EMPACOTAMENTO_ENTRADA_INVALIDA,
    EMPACOTAMENTO_ERRO_ALOCACAO
} StatusEmpacotamento;

StatusEmpacotamento primeiroAjusteDecrescente(const MapaVetor* itens,
                                             int capacidade_caixa,
                                             Empacotamento** resultado);

StatusEmpacotamento branchAndBound(const MapaVetor* itens,
                                   int capacidade_caixa,
                                   Empacotamento** resultado);

StatusEmpacotamento algoritmoGenetico(const MapaVetor* itens,
                                     int capacidade_caixa,
                                     Empacotamento** resultado);

void liberarEmpacotamento(Empacotamento* empacotamento);

#endif
