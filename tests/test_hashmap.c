#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hashmap.h"

int main(void) {
    MapaHash* mapa = criarMapaHash();
    assert(mapa != NULL);
    assert(mapa->tamanho == 0);
    assert(mapa->capacidade > 0);

    adicionarEntradaMapaHash(mapa, "alpha", 10);
    adicionarEntradaMapaHash(mapa, "beta", 20);
    adicionarEntradaMapaHash(mapa, "gamma", 30);

    assert(mapa->tamanho == 3);

    Entrada* encontrado = buscarEntradaMapaHash(mapa, "beta");
    assert(encontrado != NULL);
    assert(strcmp(encontrado->nome, "beta") == 0);
    assert(encontrado->valor == 20);

    assert(buscarEntradaMapaHash(mapa, "missing") == NULL);

    removerEntradaMapaHash(mapa, "beta");
    assert(mapa->tamanho == 2);
    assert(buscarEntradaMapaHash(mapa, "beta") == NULL);

    adicionarEntradaMapaHash(mapa, "alpha", 99);
    encontrado = buscarEntradaMapaHash(mapa, "alpha");
    assert(encontrado != NULL);
    assert(encontrado->valor == 99);

    int hash_alpha = calcularHash("alpha");
    int hash_beta = calcularHash("beta");
    assert(hash_alpha != -1);
    assert(hash_beta != -1);
    assert(hash_alpha != hash_beta);

    for (int i = 0; i < 100; i++) {
        char* chave = malloc(32);
        snprintf(chave, 32, "item-%d", i);
        adicionarEntradaMapaHash(mapa, chave, i);
    }

    assert(mapa->tamanho >= 102);
    assert(buscarEntradaMapaHash(mapa, "item-99") != NULL);

    for (int i = 0; i < 100; i++) {
        char* chave = malloc(32);
        snprintf(chave, 32, "item-%d", i);

        Entrada* entrada = buscarEntradaMapaHash(mapa, chave);

        assert(entrada != NULL);
        assert(strcmp(entrada->nome, chave) == 0);
        assert(entrada->valor == i);

        removerEntradaMapaHash(mapa, chave);
        assert(buscarEntradaMapaHash(mapa, chave) == NULL);
        free(chave);
    }

    assert(mapa->tamanho == 2);
    liberarMapaVetor(mapa->baldes[0]);
    free(mapa->baldes);
    free(mapa);

    printf("hashmap tests: ok\n");
    return 0;
}
