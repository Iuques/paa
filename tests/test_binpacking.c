#include <assert.h>
#include <stdio.h>

#include "binpacking.h"

int main(void) {
    VectorMap* items = buildVectorMap();
    assert(items != NULL);
    addEntryVectorMap(items, "a", 6);
    addEntryVectorMap(items, "b", 5);
    addEntryVectorMap(items, "c", 5);
    addEntryVectorMap(items, "d", 4);
    addEntryVectorMap(items, "e", 4);
    addEntryVectorMap(items, "f", 3);
    addEntryVectorMap(items, "g", 3);

    BinPacking* packing = NULL;
    BinPackingStatus status = firstFitDecreasing(items, 10, &packing);
    assert(status == BIN_PACKING_SUCCESS);
    assert(packing != NULL);
    assert(packing->size == 3);
    assert(packing->bin_capacity == 10);

    int packed_items = 0;
    for (int i = 0; i < packing->size; i++) {
        int calculated_load = 0;
        for (int j = 0; j < packing->bins[i]->size; j++) {
            calculated_load += packing->bins[i]->entries[j].value;
            packed_items++;
        }
        assert(calculated_load == packing->loads[i]);
        assert(calculated_load <= packing->bin_capacity);
    }
    assert(packed_items == items->size);
    freeBinPacking(packing);

    status = firstFitDecreasing(items, 0, &packing);
    assert(status == BIN_PACKING_INVALID_INPUT);
    assert(packing == NULL);

    VectorMap* invalid_items = buildVectorMap();
    assert(invalid_items != NULL);
    addEntryVectorMap(invalid_items, "too-heavy", 11);
    status = firstFitDecreasing(invalid_items, 10, &packing);
    assert(status == BIN_PACKING_INVALID_INPUT);
    assert(packing == NULL);

    freeVectorMap(invalid_items);
    freeVectorMap(items);
    printf("binpacking tests: ok\n");
    return 0;
}
