#ifndef TYPES
#define TYPES

#include <stdint.h>

#define READ 0
#define WRITE 1

//Result to give to user
struct Result {
    uint32_t cycles;
    uint32_t errors;
};

//Request from user
typedef struct {
    uint32_t addr;
    uint32_t data;
    uint8_t w;
    uint8_t user;
    uint8_t wide;
} Request;


#endif
