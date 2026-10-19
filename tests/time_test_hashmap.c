#define _POSIX_C_SOURCE 200809L

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "hashmap.h"

#define TOTAL_ITEMS 10000
#define BATCH_SIZE 100

static double get_time_seconds(void) {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (double)ts.tv_sec +
           (double)ts.tv_nsec / 1e9;
}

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

    char** chaves = malloc(TOTAL_ITEMS * sizeof(char*));
    assert(chaves != NULL);

    printf("\n");
    printf("Desempenho da busca\n");
    printf("-------------------\n");
    printf("%10s %10s %15s %15s\n",
           "Elementos",
           "Buscas",
           "Tempo (s)",
           "Media (ns)");
    printf("----------------------------------------------------------\n");

    for (int i = 0; i < TOTAL_ITEMS; i++) {
        chaves[i] = malloc(32);
        assert(chaves[i] != NULL);

        snprintf(chaves[i], 32, "item-%d", i);

        adicionarEntradaMapaHash(mapa, chaves[i], i);

        if ((i + 1) % BATCH_SIZE == 0) {
            int numero_buscas = i + 1;

            double inicio = get_time_seconds();

            for (int j = 0; j < numero_buscas; j++) {
                Entrada* entrada = buscarEntradaMapaHash(mapa, chaves[j]);

                assert(entrada != NULL);
                assert(entrada->valor == j);
            }

            double fim = get_time_seconds();

            double tempo_decorrido = fim - inicio;
            double media = tempo_decorrido / numero_buscas;

            printf("%10d %10d %15.9f %15.2f\n",
                   i + 1,
                   numero_buscas,
                   tempo_decorrido,
                   media * 1e9);
        }
    }

    free(chaves);

    printf("\n");
    printf("hashmap tests: ok\n");

    return 0;
}
