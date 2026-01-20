#ifndef DRIVER_HPP
#define DRIVER_HPP

#include <systemc.h>
#include <iostream>
#include "types.h"
#include <stdint.h>
using namespace sc_core;

SC_MODULE(DRIVER) {
    //all signals
    sc_in<bool> clk;
    sc_in<bool> ready;
    sc_in<bool> error;
    sc_in<uint32_t> read_rdata;

    sc_out<uint32_t> addr;
    sc_out<uint32_t> wdata;
    sc_out<bool> r;
    sc_out<bool> w;
    sc_out<bool> wide;
    sc_out<uint8_t> user;
    sc_out<bool> start;
    sc_out<bool> driver_done;

    // local variables
    Request* requests;
    size_t numRequests;

    struct Result* result;

    // fallback
    size_t cycles;
    size_t errors;
    uint32_t latencyRom;

    SC_HAS_PROCESS(DRIVER);

    //constructor
    DRIVER(sc_module_name name,
            Request* requests,
            uint32_t numRequests,
            struct Result* result,
            uint32_t latencyRom
        )
        : sc_module(name),
        requests(requests),
        numRequests(numRequests),
        result(result),
        cycles(0),
        errors(0),
        latencyRom(latencyRom)
    {
        SC_THREAD(behaviour);
    };

    // functionality
    void behaviour(void){
        // iterates and sychronises through all the requests and gets the result
        for(size_t i = 0; i<numRequests; i++){
            wait(clk.posedge_event());
            cycles++;

            const Request &req = requests[i];
            addr.write(req.addr);
            wdata.write(req.data);
            r.write(req.w == 0);
            w.write(req.w == 1);
            wide.write(req.wide);
            user.write(req.user);
            start.write(1);
            driver_done.write(0);

            //wait for all signals to be reset with help of driver_done
            for(int j=0 ; j<1000 ; j++) wait(clk.posedge_event());;
            
            //wait until the respective module is done
            while(!ready.read()){
                wait(clk.posedge_event());;
                cycles++;
            }

            //record hits and misses
            if (error.read()) {
                errors++;
                result->errors = errors;
            }

            driver_done.write(1);
            
            //reset values
            start.write(0);
            r.write(0);
            w.write(0);
            user.write(0);
            wide.write(0);
            addr.write(0);
            wdata.write(0);
            result->cycles = cycles;

            wait(clk.posedge_event());;
        }
        sc_stop();
    }
};

#endif