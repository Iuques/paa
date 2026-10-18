#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "includes/binpacking.h"
#include "includes/file.h"

static void freeItems(VectorMap* items) {
    if (items == NULL) {
        return;
    }

    for (int i = 0; i < items->size; i++) {
        free(items->entries[i].name);
    }
    freeVectorMap(items);
}

static const char* getFileBasename(const char* path) {
    if (path == NULL) {
        return NULL;
    }

    const char* separator = strrchr(path, '/');
    if (separator == NULL) {
        return path;
    }
    return separator + 1;
}

int main(int argc, char** argv) {
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "Uso: %s <arquivo-de-entrada> [arquivo-de-melhores-resultados]\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    int bin_capacity;
    VectorMap* items = NULL;
    FileStatus file_status =
        readFalkenauerFile(argv[1], &bin_capacity, &items);
    if (file_status != FILE_STATUS_SUCCESS) {
        if (file_status == FILE_STATUS_OPEN_ERROR) {
            fprintf(stderr, "Erro: nao foi possivel abrir ou ler '%s'.\n",
                    argv[1]);
        } else if (file_status == FILE_STATUS_INVALID_FORMAT) {
            fprintf(stderr,
                    "Erro: arquivo deve conter quantidade, capacidade e exatamente essa quantidade de pesos positivos (com comentarios // opcionais).\n");
        } else {
            fprintf(stderr, "Erro: nao foi possivel alocar os dados do arquivo.\n");
        }
        return EXIT_FAILURE;
    }

    struct timespec start_time;
    timespec_get(&start_time, TIME_UTC);

    BinPacking* packing = NULL;
    BinPackingStatus packing_status =
        firstFitDecreasing(items, bin_capacity, &packing);
    if (packing_status != BIN_PACKING_SUCCESS) {
        if (packing_status == BIN_PACKING_INVALID_INPUT) {
            fprintf(stderr,
                    "Erro: arquivo contem capacidade ou pesos invalidos.\n");
        } else {
            fprintf(stderr,
                    "Erro: nao foi possivel alocar memoria para o empacotamento.\n");
        }
        freeItems(items);
        return EXIT_FAILURE;
    }

    file_status = writePackingFile(FILE_OUT_NAME, packing);
    if (file_status != FILE_STATUS_SUCCESS) {
        fprintf(stderr, "Erro: nao foi possivel escrever '%s'.\n", FILE_OUT_NAME);
        freeBinPacking(packing);
        freeItems(items);
        return EXIT_FAILURE;
    }

    struct timespec end_time;
    timespec_get(&end_time, TIME_UTC);
    long long elapsed_ns =
        ((long long)end_time.tv_sec - (long long)start_time.tv_sec) *
            1000000000LL +
        ((long long)end_time.tv_nsec - (long long)start_time.tv_nsec);

    printf("Empacotamento concluido: %d bins. Resultado salvo em %s\n",
           packing->size, FILE_OUT_NAME);
    printf("Tempo de execucao: %lld ns\n", elapsed_ns);

    if (argc == 3) {
        const char* input_name = getFileBasename(argv[1]);
        int best_bins = -1;
        file_status = readBestResultForFile(argv[2], input_name, &best_bins);
        if (file_status == FILE_STATUS_SUCCESS) {
            printf("Melhor resultado registrado para %s: %d bins\n",
                   input_name, best_bins);
            printf("Diferenca em relacao ao melhor resultado: %d bins (%d - %d)\n",
                   packing->size - best_bins, packing->size, best_bins);
        } else if (file_status == FILE_STATUS_NOT_FOUND) {
            printf("Nenhum melhor resultado encontrado para %s no arquivo %s.\n",
                   input_name, argv[2]);
        } else if (file_status == FILE_STATUS_OPEN_ERROR) {
            fprintf(stderr, "Erro: nao foi possivel abrir ou ler '%s'.\n",
                    argv[2]);
            freeBinPacking(packing);
            freeItems(items);
            return EXIT_FAILURE;
        } else {
            fprintf(stderr,
                    "Erro: arquivo de melhores resultados '%s' esta em formato invalido.\n",
                    argv[2]);
            freeBinPacking(packing);
            freeItems(items);
            return EXIT_FAILURE;
        }
    }

    freeBinPacking(packing);
    freeItems(items);
    return EXIT_SUCCESS;
}
