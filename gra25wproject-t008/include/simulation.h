#ifndef SIMULATION_H
#define SIMULATION_H

#include <stdint.h>
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

struct Result runSimulation(
    uint32_t cycles,
    const char* tracefile,
    uint32_t latencyRom,
    uint32_t romSize,
    uint32_t blockSize,
    uint32_t* romContent,
    uint32_t numRequests,
    Request* requests
);

#ifdef __cplusplus
}
#endif

#endif