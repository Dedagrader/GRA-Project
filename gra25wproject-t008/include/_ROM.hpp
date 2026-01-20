#ifndef ROM_HPP
#define ROM_HPP

#include <vector>
#include <systemc.h>
#include <iostream>
#include "types.h"
#include <stdint.h>
using namespace sc_core;

SC_MODULE(ROM) {
    // all signals
    sc_in<bool> clk;
    sc_in<uint32_t> rom_addr;
    sc_in<bool> rom_ready;
    sc_in<uint8_t> rom_skip;
    sc_in<bool> rom_wide;
    sc_in<bool> driver_done;

    // Last related
    sc_out<bool> error;
    sc_out<uint32_t> read_rdata;
    sc_out<bool> read_ready;
    sc_out<bool> rom_done;

    // fallback
    std::vector<uint8_t> rom;
    uint32_t romSize;
    uint32_t blockSize;
    uint32_t* romContent;
    uint32_t latencyROM;
    size_t errors;

    SC_HAS_PROCESS(ROM);

    // constructor
    ROM(sc_module_name name, 
        uint32_t* romContent, 
        uint32_t romSize,
        uint32_t blockSize,
        uint32_t latencyROM
    ) 
    : sc_module(name),
    romSize(romSize),
    blockSize(blockSize),
    romContent(romContent),
    latencyROM(latencyROM),
    errors(0)
    {
        SC_THREAD(behaviour);
    }

    // functionality
    void behaviour(void){
        // initialise the ROM first
        rom.resize(romSize, 0x00);
        uint32_t max_words = romSize / 4;
        for (uint32_t i = 0; i < max_words; ++i) {
            uint32_t word = romContent[i];
            rom[4*i + 0] = (word >> 0)  & 0xFF;
            rom[4*i + 1] = (word >> 8)  & 0xFF;
            rom[4*i + 2] = (word >> 16) & 0xFF;
            rom[4*i + 3] = (word >> 24) & 0xFF;
        }

        while(true){
            wait(driver_done.posedge_event());

            read_ready.write(0);
            error.write(0);
            read_rdata.write(0);
            rom_done.write(1);

            wait(rom_ready.posedge_event());
            rom_done.write(0);
            
            // error occured
            if (rom_skip.read() == 2) {
                error.write(1);
                read_rdata.write(0);
                read_ready.write(1);;
                continue;
            } 

            // memory access
            if (rom_skip.read() == 1) {
                error.write(0);
                read_rdata.write(rom_addr.read());
                read_ready.write(1);
                continue;
            } 

            // rom access
            // 4 byte access
            if(rom_wide.read()) {
                uint32_t base = rom_addr.read() & ~0x3;
                uint32_t value = 0;
                value |= static_cast<uint32_t>(rom[base + 0]) << 0;
                value |= static_cast<uint32_t>(rom[base + 1]) << 8;
                value |= static_cast<uint32_t>(rom[base + 2]) << 16;
                value |= static_cast<uint32_t>(rom[base + 3]) << 24;

                error.write(0);
                read_rdata.write(value);
                read_ready.write(1);
                continue;
            }
            // 1 byte access
            else {
                uint8_t byte = rom[rom_addr.read()];
                error.write(0);
                read_rdata.write(static_cast<uint32_t>(byte)); // upper bits = 0
                read_ready.write(1);
                continue;
            }
        }
    }
};

#endif