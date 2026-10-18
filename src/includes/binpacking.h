#ifndef BINPACKING_H
#define BINPACKING_H

#include "vectormap.h"

typedef struct BinPacking {
    VectorMap** bins;
    int* loads;
    int size;
    int bin_capacity;
} BinPacking;

typedef enum BinPackingStatus {
    BIN_PACKING_SUCCESS,
    BIN_PACKING_INVALID_INPUT,
    BIN_PACKING_ALLOCATION_FAILURE
} BinPackingStatus;

BinPackingStatus firstFitDecreasing(const VectorMap* items, int bin_capacity,
                                    BinPacking** result);

void freeBinPacking(BinPacking* packing);

#endif
