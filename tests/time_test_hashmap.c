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
    HashMap* map = buildHashMap();

    assert(map != NULL);
    assert(map->size == 0);
    assert(map->capacity > 0);

    /*
     * Testes funcionais
     */
    addEntryHashMap(map, "alpha", 10);
    addEntryHashMap(map, "beta", 20);
    addEntryHashMap(map, "gamma", 30);

    assert(map->size == 3);

    Entry* found = searchEntryHashMap(map, "beta");
    assert(found != NULL);
    assert(strcmp(found->name, "beta") == 0);
    assert(found->value == 20);

    assert(searchEntryHashMap(map, "missing") == NULL);

    removeEntryHashMap(map, "beta");
    assert(map->size == 2);
    assert(searchEntryHashMap(map, "beta") == NULL);

    addEntryHashMap(map, "alpha", 99);

    found = searchEntryHashMap(map, "alpha");
    assert(found != NULL);
    assert(found->value == 99);

    int hash_alpha = hash("alpha");
    int hash_beta = hash("beta");

    assert(hash_alpha != -1);
    assert(hash_beta != -1);
    assert(hash_alpha != hash_beta);

    /*
     * Teste de desempenho
     */

    char** keys = malloc(TOTAL_ITEMS * sizeof(char*));
    assert(keys != NULL);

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
        keys[i] = malloc(32);
        assert(keys[i] != NULL);

        snprintf(keys[i], 32, "item-%d", i);

        addEntryHashMap(map, keys[i], i);

        /*
         * A cada 100 elementos, mede as buscas.
         */
        if ((i + 1) % BATCH_SIZE == 0) {
            int number_of_searches = i + 1;

            double start = get_time_seconds();

            for (int j = 0; j < number_of_searches; j++) {
                Entry* entry = searchEntryHashMap(map, keys[j]);

                assert(entry != NULL);
                assert(entry->value == j);
            }

            double end = get_time_seconds();

            double elapsed = end - start;
            double average = elapsed / number_of_searches;

            printf("%10d %10d %15.9f %15.2f\n",
                   i + 1,
                   number_of_searches,
                   elapsed,
                   average * 1e9);
        }
    }

    /*
     * Libera as chaves.
     *
     * Só faça isso se o seu HashMap NÃO for responsável
     * por liberar os nomes das entradas.
     */
    free(keys);

    printf("\n");
    printf("hashmap tests: ok\n");

    return 0;
}