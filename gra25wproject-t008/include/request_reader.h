#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include "types.h"

// Convert hexadecimal or decimal string to uint32_t
static int parse_hex_or_dec(const char* str, uint32_t* out) {
    if (strncmp(str, "0x", 2) == 0 || strncmp(str, "0X", 2) == 0) {
        return sscanf(str, "%x", out) == 1;
    } else {
        return sscanf(str, "%u", out) == 1;
    }
}

// Remove leading or trailing white space
static void trim(char* str) {
    // Skip leading whitespace
    char *start = str;
    while (isspace(*start)) start++;
    if (start != str) {
        memmove(str, start, strlen(start) + 1);
    }

    // Trim trailing whitespace
    char* end = str + strlen(str) - 1;
    while (end > str && isspace(*end)) {
        *end = '\0';
        end--;
    }
}

// Main CSV parsing function
static Request* read_csv(const char* filename, size_t* out_len) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        perror("Could not open CSV file");
        return NULL;
    }

    char line[256];
    Request* requests = (Request*) malloc(4096 * sizeof(Request));
    size_t count = 0;

    while (fgets(line, sizeof(line), file)) {
        // strtok and sscanf are not able to read empty data slots
        // so i have to do it manually
        char *fields[5];
        int field = 0;
        fields[field++] = line;
        for (char *p = line; *p && field < 5; p++) {
            if (*p == ',') {
            *p = '\0';
            fields[field++] = p + 1;
            }   
        }

        char *type = fields[0];
        char *addr_str = fields[1];
        char *data_str = fields[2];
        char *user_str = fields[3];
        char *wide_str = fields[4];

        // Trim all string parts to remove unwanted spaces
        trim(type);
        trim(addr_str);
        trim(data_str);
        trim(user_str);
        trim(wide_str);
        Request r = {0};

        // Validate adress format and characters
        if (!parse_hex_or_dec(addr_str, &r.addr)) {
            fprintf(stderr, "Invalid address format: %s\n", addr_str);
            exit(1);
        }

        // Validate user format and characters
        uint32_t user_tmp;
        if (!parse_hex_or_dec(user_str, &user_tmp) || user_tmp > 255) {
            fprintf(stderr, "Invalid user: %s\n", user_str);
            exit(1);
        }
        r.user = (uint8_t)user_tmp;

        // Validate Wide column
        if (wide_str[0] == 'T')
            r.wide = 1;
        else if (wide_str[0] == 'F')
            r.wide = 0;
        else {
            fprintf(stderr, "Invalid wide flag: %s\n", wide_str);
            exit(1);
        }

        // Validate Type column
        if (toupper(type[0]) == 'W') {
            r.w = 1;
            // Data is missing &&
            // Validate data format and characters
            if (data_str[0] == '\0' || !parse_hex_or_dec(data_str, &r.data)) {
                fprintf(stderr, "Missing data\n");
                exit(1);
            }
            // Data is bigger than how much can be written
            if (!r.wide && r.data > 0xFF) {
                fprintf(stderr, "Too much data: %u\n", r.data);
                exit(1);
            }

        } else if (toupper(type[0]) == 'R') {
            r.w = 0;
            // Not required data field
            if (data_str[0] != '\0') {
                fprintf(stderr, "Read must not have data\n");
                exit(1);
            }
            r.data = 0;

        } else {
            fprintf(stderr, "Unknown request type: %s\n", type);
            exit(1);
        }   

        // Store valid request
        requests[count++] = r;
    }

    fclose(file);
    *out_len = count;
    return requests;
}
