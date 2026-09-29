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
    VectorMap* map = buildVectorMap();

    assert(map != NULL);
    assert(map->size == 0);
    assert(map->capacity >= 10);

    char** keys = malloc(TOTAL_ITEMS * sizeof(char*));
    assert(keys != NULL);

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
        keys[i] = malloc(32);
        assert(keys[i] != NULL);

        snprintf(keys[i], 32, "item-%d", i);

        addEntryVectorMap(map, keys[i], i);

        /*
         * A cada 100 elementos, mede o tempo das buscas.
         */
        if ((i + 1) % BATCH_SIZE == 0) {
            int number_of_searches = i + 1;

            double start = get_time_seconds();

            for (int j = 0; j < number_of_searches; j++) {
                Entry* entry = searchEntryVectorMap(map, keys[j]);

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

    free(keys);

    printf("\n");
    printf("vectormap performance test: ok\n");

    return 0;
}