#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "vectormap.h"

int main(void) {
    MapaVetor* mapa = criarMapaVetor();
    assert(mapa != NULL);
    assert(mapa->tamanho == 0);
    assert(mapa->capacidade >= 10);

    adicionarEntradaMapaVetor(mapa, "alpha", 10);
    adicionarEntradaMapaVetor(mapa, "beta", 20);
    adicionarEntradaMapaVetor(mapa, "gamma", 30);

    assert(mapa->tamanho == 3);

    Entrada* encontrado = buscarEntradaMapaVetor(mapa, "beta");
    assert(encontrado != NULL);
    assert(strcmp(encontrado->nome, "beta") == 0);
    assert(encontrado->valor == 20);

    Entrada* ausente = buscarEntradaMapaVetor(mapa, "missing");
    assert(ausente == NULL);

    removerEntradaMapaVetor(mapa, "beta");
    assert(mapa->tamanho == 2);
    assert(buscarEntradaMapaVetor(mapa, "beta") == NULL);

    encontrado = buscarEntradaMapaVetor(mapa, "alpha");
    assert(encontrado != NULL);
    assert(encontrado->valor == 10);

    for (int i = 0; i < 25; i++) {
        char chave[32];
        snprintf(chave, sizeof(chave), "k%d", i);
        adicionarEntradaMapaVetor(mapa, chave, i * 10);
    }

    assert(mapa->tamanho == 27);
    assert(mapa->capacidade >= 32);
    assert(buscarEntradaMapaVetor(mapa, "k24") != NULL);

    liberarMapaVetor(mapa);
    printf("vectormap tests: ok\n");
    return 0;
}
