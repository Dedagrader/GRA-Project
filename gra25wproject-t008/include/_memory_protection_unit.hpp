#ifndef MEMORY_PROT_HPP
#define MEMORY_PROT_HPP

#include <systemc.h>
#include <iostream>
#include "types.h"
#include <stdint.h>
using namespace sc_core;

SC_MODULE(MEMORY_PROT) {
    // all signals
    sc_in<bool> clk;
    sc_in<uint32_t> addr;
    sc_in<uint32_t> wdata;
    sc_in<bool> r;
    sc_in<bool> w;
    sc_in<bool> wide;
    sc_in<uint8_t> user;
    sc_in<bool> start;
    sc_in<bool> rom_done;

    // ROM related
    sc_out<uint32_t> rom_addr;
    sc_out<bool> rom_ready;
    sc_out<uint8_t> rom_skip;
    sc_out<bool> rom_wide;

    // rom_skip == 0 -> ROM access
    // rom_skip == 1 -> Memory access (rdata written at addr)
    // rom_skip == 2 -> error

    // rom_addr is reused as data forwarding bus when rom_skip == 1

    // if it goes in the ROM it is always a read because no write can take 
    // place there and rom_skip tells the module what precisely the case is

    // memory related
    sc_in<bool> mem_ready;
    sc_in<uint32_t> mem_rdata;
    sc_out<uint32_t> mem_addr;
    sc_out<uint32_t> mem_wdata;
    sc_out<bool> mem_r;
    sc_out<bool> mem_w;

    // fallback
    uint32_t romSize;
    uint32_t blockSize;
    size_t errors;

    std::map<uint32_t, uint8_t> blockOwner;

    // gives the block index
    uint32_t getBlock(uint32_t addr) {
        return (addr - romSize) / blockSize;
    }

    // true if the user has access
    // false if no access is allowed from this user
    bool hasAccess(uint32_t addr, uint32_t size, uint8_t user) {
        uint32_t start = getBlock(addr);
        uint32_t end = getBlock(addr + size - 1);

        for (uint32_t b = start; b <= end; b++) {
            uint8_t owner = 255;
            if (blockOwner.count(b) == 1) {
                owner = blockOwner[b];
            }

            if (user == 255) continue; 
            if (owner == 255) continue;
            if (owner == user) continue;
            return false; 
        }
        return true;
    }

    // updates the ownership of the address
    void updateOwnership(uint32_t addr, uint32_t size, uint8_t user) {
        uint32_t start = getBlock(addr);
        uint32_t end   = getBlock(addr + size - 1);

        for (uint32_t b = start; b <= end; b++) {
            if (user == 255) {
                blockOwner[b] = 255;
            }
            else if (user == 0) {
                blockOwner[b] = 0;
            }
            else {
                if (blockOwner.count(b) == 0 || blockOwner[b] == 255) {
                    blockOwner[b] = user;
                }   
            }
        }
    }

    SC_HAS_PROCESS(MEMORY_PROT);

    // constructor
    MEMORY_PROT(
        sc_module_name name,
        uint32_t romSize,
        uint32_t blockSize
    ) 
    : sc_module(name),
    romSize(romSize),
    blockSize(blockSize),
    errors(0)
    {
        SC_THREAD(behaviour);
    };

    // functionality
    void behaviour(void){

        rom_ready.write(0);
        rom_skip.write(0);
        rom_addr.write(0);
        rom_wide.write(0);
        mem_r.write(0);
        mem_w.write(0);
        mem_addr.write(0);
        mem_wdata.write(0);

        bool first = true;

        while(true){

            if(!first) wait(rom_done.posedge_event());
            first = false;
            
            rom_ready.write(0);
            rom_skip.write(0);
            rom_addr.write(0);

            wait(start.posedge_event());

            // ROM access
            if (addr.read() < romSize) {
                // error because of write access
                if(w.read()) {
                    rom_skip.write(2);
                    rom_ready.write(1);
                    errors++;
                    continue;
                }

                rom_skip.write(0);
                rom_addr.write(addr.read());
                rom_wide.write(wide.read());
                rom_ready.write(1);
                continue;

            } 
            // memory access
            else { 
                // error because of user
                if (!hasAccess(addr.read(), wide.read() ? 4 : 1, user.read())) {
                    rom_skip.write(2);
                    rom_ready.write(1);
                    errors++;
                    continue;
                }
                
                uint32_t aligned_addr = addr.read() & ~0x3;
                uint32_t byte_offset  = addr.read() & 0x3;

                // mem doesnt support 1 byte read operations
                // must extract the 1 byte from the 4 byte rdata
                if(!wide.read() && r.read()) {
                    mem_addr.write(aligned_addr);
                    mem_r.write(1);
                    mem_w.write(0);

                    while(!mem_ready.read()) {
                        wait(clk.posedge_event());
                    }

                    uint32_t word = mem_rdata.read();
                    uint8_t byte  = (word >> (byte_offset * 8)) & 0xFF;

                    rom_addr.write(byte);
                    rom_wide.write(wide.read());
                    rom_skip.write(1);
                    rom_ready.write(1);
                    continue;
                }

                // mem doesnt support 1 byte write operations
                // must extract the whole 4 bytes and inject the 1 byte in between them
                // after that the 4 changed bytes should be written
                else if (!wide.read() && w.read()) {
                    mem_addr.write(aligned_addr);
                    mem_r.write(1);
                    mem_w.write(0);

                    while(!mem_ready.read()) {
                        wait(clk.posedge_event());
                    }

                    // need to add the 1 byte wdata into the 4 byte rdata from mem
                    uint32_t old_word = mem_rdata.read();
                    uint8_t new_byte = wdata.read() & 0xFF;

                    uint32_t mask = ~(0xFFu << (byte_offset * 8));
                    uint32_t new_word = (old_word & mask) | (uint32_t(new_byte) << (byte_offset * 8));

                    mem_addr.write(aligned_addr);
                    mem_wdata.write(new_word);
                    mem_r.write(0);
                    mem_w.write(1);

                    while(!mem_ready.read()) {
                        wait(clk.posedge_event());
                    }

                    rom_addr.write(mem_rdata.read());
                    rom_skip.write(1);
                    rom_wide.write(wide.read());
                    rom_ready.write(1);
                    updateOwnership(addr.read(), wide.read() ? 4 : 1, user.read());
                    continue;
                }

                // 4 byte read and write
                mem_addr.write(aligned_addr);
                if (w.read()) mem_wdata.write(wdata.read());
                mem_r.write(r.read());
                mem_w.write(w.read());
                
                while(!mem_ready.read()) {
                    wait(clk.posedge_event());
                }

                rom_addr.write(mem_rdata.read());
                rom_skip.write(1);
                rom_wide.write(wide.read());
                rom_ready.write(1);
                if (w.read()) updateOwnership(addr.read(), wide.read() ? 4 : 1, user.read());
                continue;
            }
        }
    }
};

#endif