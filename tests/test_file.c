#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "file.h"

#define TEST_INPUT "tests/bin/falkenauer_input.txt"
#define TEST_OUTPUT "tests/bin/falkenauer_output.txt"

static void freeItems(VectorMap* items) {
    if (items == NULL) {
        return;
    }
    for (int i = 0; i < items->size; i++) {
        free(items->entries[i].name);
    }
    freeVectorMap(items);
}

int main(void) {
    FILE* input = fopen(TEST_INPUT, "w");
    assert(input != NULL);
    fputs("4 // item count\n"
          "10 // bin capacity\n"
          "6 // item weights\n"
          "5\n"
          "5\n"
          "4\n", input);
    assert(fclose(input) == 0);

    int bin_capacity = 0;
    VectorMap* items = NULL;
    assert(readFalkenauerFile(TEST_INPUT, &bin_capacity, &items) ==
           FILE_STATUS_SUCCESS);
    assert(bin_capacity == 10);
    assert(items != NULL);
    assert(items->size == 4);
    assert(strcmp(items->entries[0].name, "item-1") == 0);
    assert(items->entries[3].value == 4);

    BinPacking* packing = NULL;
    assert(firstFitDecreasing(items, bin_capacity, &packing) ==
           BIN_PACKING_SUCCESS);
    assert(packing->size == 2);
    assert(writePackingFile(TEST_OUTPUT, packing) == FILE_STATUS_SUCCESS);

    FILE* output = fopen(TEST_OUTPUT, "r");
    assert(output != NULL);
    char result[256];
    size_t bytes_read = fread(result, 1, sizeof(result) - 1, output);
    result[bytes_read] = '\0';
    assert(fclose(output) == 0);
    assert(strstr(result, "Bins utilizados: 2") != NULL);
    assert(strstr(result, "item-1 (6)") != NULL);

    const char* best_results = "tests/bin/best_results.txt";
    FILE* best = fopen(best_results, "w");
    assert(best != NULL);
    fputs("example.txt\t2\n"
          "falkenauer_input.txt\t1\n",
          best);
    assert(fclose(best) == 0);
    int best_bins = -1;
    assert(readBestResultForFile(best_results, "falkenauer_input.txt",
                                &best_bins) == FILE_STATUS_SUCCESS);
    assert(best_bins == 1);
    assert(readBestResultForFile(best_results, "missing.txt", &best_bins) ==
           FILE_STATUS_NOT_FOUND);
    assert(remove(best_results) == 0);

    freeBinPacking(packing);
    freeItems(items);

    input = fopen(TEST_INPUT, "w");
    assert(input != NULL);
    fputs("2\n10\n6\n", input);
    assert(fclose(input) == 0);
    assert(readFalkenauerFile(TEST_INPUT, &bin_capacity, &items) ==
           FILE_STATUS_INVALID_FORMAT);
    assert(items == NULL);

    assert(remove(TEST_INPUT) == 0);
    assert(remove(TEST_OUTPUT) == 0);
    printf("file tests: ok\n");
    return 0;
}
