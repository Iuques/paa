#define _POSIX_C_SOURCE 200809L

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "vectormap.h"

#define TOTAL_ITEMS 10000
#define BATCH_SIZE 100

static double get_time_seconds(void) {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (double)ts.tv_sec +
           (double)ts.tv_nsec / 1e9;
}

int main(void) {
    MapaVetor* mapa = criarMapaVetor();

    assert(mapa != NULL);
    assert(mapa->tamanho == 0);
    assert(mapa->capacidade >= 10);

    char** chaves = malloc(TOTAL_ITEMS * sizeof(char*));
    assert(chaves != NULL);

    printf("\n");
    printf("Desempenho da busca - VectorMap\n");
    printf("--------------------------------\n");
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

        adicionarEntradaMapaVetor(mapa, chaves[i], i);

        if ((i + 1) % BATCH_SIZE == 0) {
            int numero_buscas = i + 1;

            double inicio = get_time_seconds();

            for (int j = 0; j < numero_buscas; j++) {
                Entrada* entrada = buscarEntradaMapaVetor(mapa, chaves[j]);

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
    liberarMapaVetor(mapa);

    printf("\n");
    printf("vectormap performance test: ok\n");

    return 0;
}
