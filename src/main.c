#include <stdio.h>
#include <stdlib.h>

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

int main(int argc, char** argv) {
    if (argc != 2) {
        fprintf(stderr, "Uso: %s <arquivo-de-entrada>\n", argv[0]);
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

    printf("Empacotamento concluido: %d bins. Resultado salvo em %s\n",
           packing->size, FILE_OUT_NAME);

    freeBinPacking(packing);
    freeItems(items);
    return EXIT_SUCCESS;
}
