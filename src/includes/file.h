#ifndef FILE_H
#define FILE_H

#include "binpacking.h"

#define FILE_OUT_NAME "output.txt"

typedef enum FileStatus {
    FILE_STATUS_SUCCESS,
    FILE_STATUS_OPEN_ERROR,
    FILE_STATUS_INVALID_FORMAT,
    FILE_STATUS_ALLOCATION_ERROR,
    FILE_STATUS_WRITE_ERROR
} FileStatus;

FileStatus readFalkenauerFile(const char* path, int* bin_capacity,
                              VectorMap** items);

FileStatus writePackingFile(const char* path, const BinPacking* packing);

#endif
