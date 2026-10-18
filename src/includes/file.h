#ifndef FILE_H
#define FILE_H

#include "binpacking.h"

#define FILE_OUT_NAME "output.txt"

typedef enum FileStatus {
    FILE_STATUS_SUCCESS,
    FILE_STATUS_OPEN_ERROR,
    FILE_STATUS_INVALID_FORMAT,
    FILE_STATUS_ALLOCATION_ERROR,
    FILE_STATUS_WRITE_ERROR,
    FILE_STATUS_NOT_FOUND
} FileStatus;

FileStatus readFalkenauerFile(const char* path, int* bin_capacity,
                              VectorMap** items);

FileStatus readBestResultForFile(const char* path, const char* file_name,
                                int* best_bins);

FileStatus writePackingFile(const char* path, const BinPacking* packing);

#endif
