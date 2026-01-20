#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include "types.h"

static int parse_hex_or_dec_second(const char* str, uint32_t* out) {
    if (strncmp(str, "0x", 2) == 0 || strncmp(str, "0X", 2) == 0) {
        return sscanf(str, "%x", out) == 1;
    } else {
        return sscanf(str, "%u", out) == 1;
    }
}

static uint32_t* read_content(const char* filename, size_t* content_size){
    FILE* file = fopen(filename, "r");
    if (!file) {
        perror("Could not open ROMcontent file");
        return NULL;
    }

    char line[256];
    uint32_t* content = (uint32_t*) malloc(4096 * sizeof(uint32_t));
    size_t count = 0;

    while (fgets(line, sizeof(line), file)) {
        // remove '\n'
        line[strcspn(line, "\n")] = '\0';

        // empyty lines == empty content in ROM ??
        if (line[0] == '\0') {
            content[count++] = 0;
            continue;
        }

        uint32_t value;
        if (!parse_hex_or_dec_second(line, &value)) {
            fprintf(stderr, "Invalid number in ROMcontent file: %s\n", line);
            free(content);
            fclose(file);
            return NULL;
        }

        content[count++] = value;
    }

    fclose(file);
    *content_size = count;
    return content;
}