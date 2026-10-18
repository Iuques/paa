#include "includes/file.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INPUT_LINE_SIZE 4096

static void freeItems(VectorMap* items) {
    if (items == NULL) {
        return;
    }

    for (int i = 0; i < items->size; i++) {
        free(items->entries[i].name);
    }
    freeVectorMap(items);
}

static int parseInteger(char** cursor, int* value) {
    errno = 0;
    char* end;
    long parsed = strtol(*cursor, &end, 10);
    if (*cursor == end || errno == ERANGE ||
        parsed < INT_MIN || parsed > INT_MAX) {
        return 0;
    }

    *cursor = end;
    *value = (int)parsed;
    return 1;
}

static int addItem(VectorMap* items, int index, int weight) {
    char name[32];
    int length = snprintf(name, sizeof(name), "item-%d", index + 1);
    if (length < 0 || (size_t)length >= sizeof(name)) {
        return 0;
    }

    char* item_name = malloc((size_t)length + 1);
    if (item_name == NULL) {
        return 0;
    }
    memcpy(item_name, name, (size_t)length + 1);

    int previous_size = items->size;
    addEntryVectorMap(items, item_name, weight);
    if (items->size != previous_size + 1) {
        free(item_name);
        return 0;
    }
    return 1;
}

FileStatus readBestResultForFile(const char* path, const char* file_name,
                                int* best_bins) {
    if (path == NULL || file_name == NULL || best_bins == NULL) {
        return FILE_STATUS_INVALID_FORMAT;
    }

    FILE* input = fopen(path, "r");
    if (input == NULL) {
        return FILE_STATUS_OPEN_ERROR;
    }

    char line[INPUT_LINE_SIZE];
    int found = 0;
    FileStatus status = FILE_STATUS_NOT_FOUND;

    while (fgets(line, sizeof(line), input) != NULL) {
        char* cursor = line;
        while (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' ||
               *cursor == '\n' || *cursor == '\v' || *cursor == '\f') {
            cursor++;
        }
        if (*cursor == '\0' || *cursor == '#') {
            continue;
        }

        char* first = cursor;
        while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t' &&
               *cursor != '\r' && *cursor != '\n' && *cursor != '\v' &&
               *cursor != '\f') {
            cursor++;
        }
        if (*cursor != '\0') {
            *cursor = '\0';
            cursor++;
        }

        if (strcmp(first, file_name) != 0) {
            continue;
        }

        while (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' ||
               *cursor == '\n' || *cursor == '\v' || *cursor == '\f') {
            cursor++;
        }
        if (*cursor == '\0') {
            status = FILE_STATUS_INVALID_FORMAT;
            break;
        }

        errno = 0;
        char* end = NULL;
        long parsed = strtol(cursor, &end, 10);
        if (cursor == end || errno == ERANGE || parsed < 0 || parsed > INT_MAX) {
            status = FILE_STATUS_INVALID_FORMAT;
            break;
        }

        *best_bins = (int)parsed;
        found = 1;
        status = FILE_STATUS_SUCCESS;
        break;
    }

    if (ferror(input)) {
        status = FILE_STATUS_OPEN_ERROR;
    }

    if (fclose(input) != 0 && status == FILE_STATUS_SUCCESS) {
        status = FILE_STATUS_OPEN_ERROR;
    }

    if (!found && status == FILE_STATUS_NOT_FOUND) {
        return FILE_STATUS_NOT_FOUND;
    }

    return status;
}

FileStatus readFalkenauerFile(const char* path, int* bin_capacity,
                              VectorMap** items) {
    if (path == NULL || bin_capacity == NULL || items == NULL) {
        return FILE_STATUS_INVALID_FORMAT;
    }
    *items = NULL;

    FILE* input = fopen(path, "r");
    if (input == NULL) {
        return FILE_STATUS_OPEN_ERROR;
    }

    VectorMap* parsed_items = buildVectorMap();
    if (parsed_items == NULL) {
        fclose(input);
        return FILE_STATUS_ALLOCATION_ERROR;
    }

    char line[INPUT_LINE_SIZE];
    int item_count = -1;
    int capacity = 0;
    int values_read = 0;
    int line_number = 0;
    FileStatus status = FILE_STATUS_SUCCESS;

    while (fgets(line, sizeof(line), input) != NULL) {
        line_number++;
        size_t line_length = strlen(line);
        if (line_length > 0 && line[line_length - 1] != '\n' && !feof(input)) {
            int character;
            while ((character = fgetc(input)) != '\n' && character != EOF) {
            }
            status = FILE_STATUS_INVALID_FORMAT;
            break;
        }

        char* comment = strstr(line, "//");
        if (comment != NULL) {
            *comment = '\0';
        }

        char* cursor = line;
        while (*cursor != '\0') {
            while (*cursor == ' ' || *cursor == '\t' ||
                   *cursor == '\r' || *cursor == '\n' ||
                   *cursor == '\v' || *cursor == '\f') {
                cursor++;
            }
            if (*cursor == '\0') {
                break;
            }

            int value;
            if (!parseInteger(&cursor, &value)) {
                status = FILE_STATUS_INVALID_FORMAT;
                break;
            }
            if (*cursor != '\0' && *cursor != ' ' && *cursor != '\t' &&
                *cursor != '\r' && *cursor != '\n' &&
                *cursor != '\v' && *cursor != '\f') {
                status = FILE_STATUS_INVALID_FORMAT;
                break;
            }

            if (item_count < 0) {
                if (value <= 0) {
                    status = FILE_STATUS_INVALID_FORMAT;
                    break;
                }
                item_count = value;
            } else if (capacity == 0) {
                if (value <= 0) {
                    status = FILE_STATUS_INVALID_FORMAT;
                    break;
                }
                capacity = value;
            } else {
                if (values_read >= item_count || value <= 0 ||
                    value > capacity) {
                    status = FILE_STATUS_INVALID_FORMAT;
                    break;
                }
                if (!addItem(parsed_items, values_read, value)) {
                    status = FILE_STATUS_ALLOCATION_ERROR;
                    break;
                }
                values_read++;
            }
        }
        if (status != FILE_STATUS_SUCCESS) {
            break;
        }
    }

    if (ferror(input)) {
        status = FILE_STATUS_OPEN_ERROR;
    }
    if (fclose(input) != 0 && status == FILE_STATUS_SUCCESS) {
        status = FILE_STATUS_OPEN_ERROR;
    }
    if (status == FILE_STATUS_SUCCESS &&
        (item_count < 0 || capacity <= 0 || values_read != item_count)) {
        status = FILE_STATUS_INVALID_FORMAT;
    }

    if (status != FILE_STATUS_SUCCESS) {
        freeItems(parsed_items);
        return status;
    }

    *bin_capacity = capacity;
    *items = parsed_items;
    return FILE_STATUS_SUCCESS;
}

FileStatus writePackingFile(const char* path, const BinPacking* packing) {
    if (path == NULL || packing == NULL) {
        return FILE_STATUS_WRITE_ERROR;
    }

    FILE* output = fopen(path, "w");
    if (output == NULL) {
        return FILE_STATUS_OPEN_ERROR;
    }

    int write_failed = fprintf(output, "Bins utilizados: %d\n", packing->size) < 0;
    for (int i = 0; i < packing->size && !write_failed; i++) {
        if (fprintf(output, "Bin %d (carga %d/%d):", i + 1,
                    packing->loads[i], packing->bin_capacity) < 0) {
            write_failed = 1;
            break;
        }
        for (int j = 0; j < packing->bins[i]->size; j++) {
            Entry item = packing->bins[i]->entries[j];
            if (fprintf(output, " %s (%d)", item.name, item.value) < 0) {
                write_failed = 1;
                break;
            }
        }
        if (!write_failed && fputc('\n', output) == EOF) {
            write_failed = 1;
        }
    }

    if (fclose(output) != 0) {
        write_failed = 1;
    }
    return write_failed ? FILE_STATUS_WRITE_ERROR : FILE_STATUS_SUCCESS;
}
