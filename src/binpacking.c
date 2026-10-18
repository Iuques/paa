#include "includes/binpacking.h"

#include <stdlib.h>

typedef struct SortableEntry {
    Entry entry;
    int original_index;
} SortableEntry;

static int compareEntriesDescending(const void* left, const void* right) {
    const SortableEntry* first = left;
    const SortableEntry* second = right;

    if (first->entry.value != second->entry.value) {
        return first->entry.value < second->entry.value ? 1 : -1;
    }
    return first->original_index - second->original_index;
}

void freeBinPacking(BinPacking* packing) {
    if (packing == NULL) {
        return;
    }

    if (packing->bins != NULL) {
        for (int i = 0; i < packing->size; i++) {
            freeVectorMap(packing->bins[i]);
        }
    }
    free(packing->bins);
    free(packing->loads);
    free(packing);
}

BinPackingStatus firstFitDecreasing(const VectorMap* items, int bin_capacity,
                                    BinPacking** result) {
    if (result == NULL) {
        return BIN_PACKING_INVALID_INPUT;
    }
    *result = NULL;

    if (items == NULL || bin_capacity <= 0) {
        return BIN_PACKING_INVALID_INPUT;
    }
    for (int i = 0; i < items->size; i++) {
        if (items->entries[i].name == NULL || items->entries[i].value <= 0 ||
            items->entries[i].value > bin_capacity) {
            return BIN_PACKING_INVALID_INPUT;
        }
    }

    BinPacking* packing = malloc(sizeof(BinPacking));
    if (packing == NULL) {
        return BIN_PACKING_ALLOCATION_FAILURE;
    }
    packing->bins = NULL;
    packing->loads = NULL;
    packing->size = 0;
    packing->bin_capacity = bin_capacity;

    SortableEntry* sorted = NULL;
    if (items->size > 0) {
        sorted = malloc((size_t)items->size * sizeof(SortableEntry));
        packing->bins = calloc((size_t)items->size, sizeof(VectorMap*));
        packing->loads = calloc((size_t)items->size, sizeof(int));
        if (sorted == NULL || packing->bins == NULL || packing->loads == NULL) {
            free(sorted);
            freeBinPacking(packing);
            return BIN_PACKING_ALLOCATION_FAILURE;
        }

        for (int i = 0; i < items->size; i++) {
            sorted[i] = (SortableEntry){
                .entry = items->entries[i],
                .original_index = i
            };
        }
        qsort(sorted, (size_t)items->size, sizeof(SortableEntry),
              compareEntriesDescending);
    }

    for (int i = 0; i < items->size; i++) {
        int bin_index = 0;
        while (bin_index < packing->size &&
               sorted[i].entry.value >
                   bin_capacity - packing->loads[bin_index]) {
            bin_index++;
        }

        if (bin_index == packing->size) {
            packing->bins[packing->size] = buildVectorMap();
            if (packing->bins[packing->size] == NULL) {
                free(sorted);
                freeBinPacking(packing);
                return BIN_PACKING_ALLOCATION_FAILURE;
            }
            packing->size++;
        }

        VectorMap* bin = packing->bins[bin_index];
        int previous_size = bin->size;
        addEntryVectorMap(bin, sorted[i].entry.name, sorted[i].entry.value);
        if (bin->size != previous_size + 1) {
            free(sorted);
            freeBinPacking(packing);
            return BIN_PACKING_ALLOCATION_FAILURE;
        }
        packing->loads[bin_index] += sorted[i].entry.value;
    }

    free(sorted);
    *result = packing;
    return BIN_PACKING_SUCCESS;
}
