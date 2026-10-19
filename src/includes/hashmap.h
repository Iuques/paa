#ifndef HASHMAP_H
#define HASHMAP_H

#include "vectormap.h"

typedef struct MapaHash {
    MapaVetor** baldes;
    int tamanho;
    int capacidade;
} MapaHash;

MapaHash* criarMapaHash(void);

int calcularHash(char* chave);

void adicionarEntradaMapaHash(MapaHash* mapa, char* nome, int valor);

void duplicarCapacidadeMapaHash(MapaHash* mapa);

Entrada* buscarEntradaMapaHash(MapaHash* mapa, char* nome);

void removerEntradaMapaHash(MapaHash* mapa, char* nome);

#endif
