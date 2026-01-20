#include "_main_memory.hpp"
#include "types.h"
#include "_memory_protection_unit.hpp"
#include "_driver.hpp"
#include "_ROM.hpp"
#include <systemc>
#include "systemc.h"
#include "simulation.h"

extern "C" {
    // run this runSimulation
    struct Result runSimulation(
        uint32_t cycles,
        const char* tracefile,
        uint32_t latencyRom,
        uint32_t romSize,
        uint32_t blockSize,
        uint32_t* romContent,
        uint32_t numRequests,
        Request* requests){

        // in Extra.pdf i have included an image of the entire module. It could help to understand 
        // my project better and more easily. Thank you!

        // result with no garbage value
        struct Result result{};
        result.errors = 0;
        result.cycles = 0;

        // the sc_components
        MAIN_MEMORY main_memory("main_memory");
        std::cout << "Initializing main memory..." << std::endl;
        
        //UNTERMODUL ERSTELLEN ****
        ROM rom("rom", romContent, romSize, blockSize, latencyRom);
        MEMORY_PROT mem_prot("mem_prot", romSize, blockSize);
        DRIVER driver("driver", requests, numRequests, &result, latencyRom);

        // clock initialisation
        sc_clock clk("clk", 1000, SC_NS);

        // driver <-> memory_prot
        sc_signal<uint32_t> addr;
        sc_signal<uint32_t> wdata;
        sc_signal<bool> r;
        sc_signal<bool> w;
        sc_signal<bool> wide;
        sc_signal<uint8_t> user;
        sc_signal<bool> start;


        // memory_prot <-> main_memory
        sc_signal<bool> mem_ready;
        sc_signal<uint32_t> mem_rdata;
        sc_signal<uint32_t> mem_addr;
        sc_signal<uint32_t> mem_wdata;
        sc_signal<bool> mem_r;
        sc_signal<bool> mem_w;
        
        // memory_prot <-> rom
        sc_signal<uint32_t> rom_addr;
        sc_signal<bool> rom_ready;
        sc_signal<uint8_t> rom_skip;
        sc_signal<bool> rom_wide;
        sc_signal<bool> rom_done;

        // rom <-> driver
        sc_signal<bool> read_ready;
        sc_signal<uint32_t> read_rdata;
        sc_signal<bool> error;
        sc_signal<bool> driver_done;

        // connect driver
        driver.clk(clk);
        driver.addr(addr);
        driver.wdata(wdata);
        driver.r(r);
        driver.w(w);
        driver.wide(wide);
        driver.user(user);
        driver.start(start);
        driver.read_rdata(read_rdata);
        driver.ready(read_ready);
        driver.error(error);
        driver.driver_done(driver_done);

        // connect mem_prot
        mem_prot.clk(clk);
        mem_prot.addr(addr);
        mem_prot.wdata(wdata);
        mem_prot.r(r);
        mem_prot.w(w);
        mem_prot.wide(wide);
        mem_prot.user(user);
        mem_prot.start(start);

        mem_prot.rom_addr(rom_addr);
        mem_prot.rom_ready(rom_ready);
        mem_prot.rom_skip(rom_skip);
        mem_prot.rom_wide(rom_wide);
        mem_prot.rom_done(rom_done);

        mem_prot.mem_addr(mem_addr);
        mem_prot.mem_wdata(mem_wdata);
        mem_prot.mem_r(mem_r);
        mem_prot.mem_w(mem_w);
        mem_prot.mem_rdata(mem_rdata);
        mem_prot.mem_ready(mem_ready);

        // connect rom
        rom.clk(clk);
        rom.rom_addr(rom_addr);
        rom.rom_ready(rom_ready);
        rom.rom_skip(rom_skip);
        rom.rom_wide(rom_wide);
        rom.read_rdata(read_rdata);
        rom.read_ready(read_ready);
        rom.error(error);
        rom.driver_done(driver_done);
        rom.rom_done(rom_done);

        // connect main_memory
        main_memory.clk(clk);
        main_memory.addr(mem_addr);
        main_memory.wdata(mem_wdata);
        main_memory.r(mem_r);
        main_memory.w(mem_w);
        main_memory.rdata(mem_rdata);
        main_memory.ready(mem_ready);

        // create tracefile if not NULL
        sc_trace_file* file = NULL;
        if(tracefile != NULL){
            file = sc_create_vcd_trace_file(tracefile);
            sc_trace(file, addr, "Address");
            sc_trace(file, wdata, "Data");
            sc_trace(file, read_rdata, "Retrieved Data");
            sc_trace(file, error, "Error");
            sc_trace(file, wide, "Wide");
            sc_trace(file, user, "User");
            sc_trace(file, r, "Read");
            sc_trace(file, w, "Write");
        }

        // cycles == 0 means no cycle count was given, 
        // should normally process the requests until the end
        if(cycles == 0)
            sc_start();
        else
        // simulate the number of cycles, low number of cycles will lead to error 
        // because each request requires a substatntial amount of cycles to run until its end
        // especialy misses!
            sc_start(cycles * clk.period());

        return result;
    }
}


int sc_main(int argc, char *argv[]) {
    return 0;
}