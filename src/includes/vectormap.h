#ifndef VECTORMAP_H
#define VECTORMAP_H

#include "entry.h"

typedef struct MapaVetor {
    Entrada* entradas;
    int tamanho;
    int capacidade;
} MapaVetor;

MapaVetor* criarMapaVetor(void);

void liberarMapaVetor(MapaVetor* mapa);

void adicionarEntradaMapaVetor(MapaVetor* mapa, char* nome, int valor);

void duplicarCapacidadeMapaVetor(MapaVetor* mapa);

Entrada* buscarEntradaMapaVetor(MapaVetor* mapa, char* nome);

void removerEntradaMapaVetor(MapaVetor* mapa, char* nome);

#endif
