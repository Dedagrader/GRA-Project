#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <getopt.h>
#include <unistd.h>
#include <stdbool.h>
#include "types.h"
#include "request_reader.h"
#include "romcontent_reader.h"
#include "simulation.h"

// extern "C" struct Result runSimulation(uint32_t, const char*, uint32_t, uint32_t, uint32_t, uint32_t*, uint32_t, Request*);

// helper to check all given values from user is in power of 2
bool isPowerOf2(uint32_t n){
    if (n==0) return 0;
    while(n % 2 == 0){
        n = n / 2;
    }
    return n == 1;
}

int main(int argc, char** argv){
    //required by the getopt_long
	struct option longopts[] = {
        {
            "latency-rom",1,NULL,'a'
        },
        {
            "rom-size",1,NULL,'b'
        },
        {
            "block-size",1,NULL,'c'
        },
        {
            "rom-content",1,NULL,'d'
        },
        {
            "cycles",1,NULL,'e'
        }, 
        {
            "tf",1,NULL,'t'
        },
        {
            "help",0,NULL,'h'
        },
        //0 value
        {
            NULL, 0, NULL, 0
        }
    };

    const char* help_message = 
    "Mandatory options:\n\t"
    "<file> | Path zum CSV Eingabedatei\n\n\t"
    "Optional args:\n\t"
    "--latency-rom | Latenz des ROMs in Clockzyklen\n\t"
    "--rom-size | Größe des ROMs in bytes (min. 0)\n\t"
    "--block-size | größe eines Speicherblocks in Bytes\n\t"
    "--rom-content | Der Pfad zu einer Dater, die den Inhalt des ROMs enthält\n\t"
    "--cycles | Die Anzahl der Zyklen, die simuliert werden sollen\n\t"
    "--tf <path> | Erstellt ein Tracefile\n\t"
    "--help | Gibt genau diese Beschreibung aus und beendet das Programm\n\t";

    // required for getopt
    const char* optstring = "a:b:c:d:e:t:h";
    int option = 0;
    int ints_processed = 0;
 
    // default values
    uint32_t cycles = 1000;
    char* trace_path = NULL;
    uint32_t latencyRom = 1;
    uint32_t romSize = 0;
    uint32_t blockSize = 0x20;
    char* romFilePath = NULL;
    char* csv_source = NULL;

    // reading the values from user and checking false inputs
    // use of all safe helper functions
    while((option = getopt_long(argc, argv, optstring, longopts, NULL)) != -1){
        switch(option){
        case 'h': 
            printf("%s", help_message);
            return 0;
        case 't':
            trace_path = (char*) malloc(255);
            strncpy(trace_path, optarg, 254);
            break;
        case 'a':
			latencyRom = strtoull(optarg, NULL, 10);
    		break;    
        case 'b':
			romSize = strtoull(optarg, NULL, 10);
            if (!isPowerOf2(romSize) && romSize != 0){
                printf("ERROR: Größe des ROMs muss nur Zweierpotenzen oder 0 sein\n");
                return 1;
            }
    		break;
        case 'c':
			blockSize = strtoull(optarg, NULL, 10);
            if (!isPowerOf2(blockSize)){
                printf("ERROR: Größe des Speicherblocks muss nur Zweierpotenzen sein\n");
                return 1;
            }
    		break;  
        case 'd':
			romFilePath = optarg;
    		break;     
        case 'e':
        	cycles = strtoull(optarg, NULL, 10);
        	break;
        default:
            //false input handling
            printf("ERROR: Invalid option\\missing argument!\n");
            return 1;
        }
    }
    
    // such a case would lead to multiple errors
    if(blockSize > romSize) {
        printf("ERROR: Größe des Speicherblocks darf nicht großer als der Größe des ROMs sein\n");
        return 1;
    }
    
    // false input handling
    if(optind == argc){
        printf("ERROR: No CSV input file\n");
        return 1;
    }
    csv_source = argv[optind];

    // all info given back to user as confirmation of inputs
    // helps in testing also
    printf("Latenz des ROMs: %u\n", latencyRom);
    printf("Größe des ROMs: %u\n", romSize);
    printf("Größe des Speicherblocks: %u\n", blockSize);
    printf("Anzahl der Zyklen: %u\n", cycles);

    // ROM content initialisation
    // through code in ROMcontent_reader.h
    size_t content_size = 0;
    uint32_t* romContent = read_content(romFilePath, &content_size);

    // error handling when there is more content than space in the ROM
    // content_size signifies the number of 32 bit values -> content_size*4 gives the bytes
    if (content_size*4 > romSize) {
        printf("ERROR: ROM content (%zu bytes), ROM Größe (%u bytes)\n", content_size*4, romSize);
        return 1;
    }

    // add 0s to the end of the content depending on how much remaining space there is
    if (content_size*4<= romSize) {
        size_t new_size = content_size + (romSize - content_size*4)/4; 
        for (size_t i = content_size; i < new_size; i++) {
            romContent[i] = 0;
        }
    }

    // translation of the CSV file
    // through code in request_reader.h
    size_t request_size = 0;
    Request* requests = read_csv(csv_source, &request_size);

    // only for beautification of code
    printf("%ld requests processeing...\n", request_size);

    // simulate the cache and run it
    struct Result result = runSimulation(
        cycles,trace_path,latencyRom,romSize,blockSize,romContent,request_size,requests 
    );

    /*
        Parameters for runSimulation(...):
        uint32_t cycles,
        const char* tracefile,
        uint32_t latencyRom,
        uint32_t romSize,
        uint32_t blockSize,
        uint32_t* romContent,
        uint32_t numRequests,
        struct Request* requests
    */

    // give back the result
    printf("Statistics: \n\tCycles: %u\n\tErrors: %u", result.cycles, result.errors);

    // free space
    free(requests);
    free(romContent);
    if(trace_path) free(trace_path);

	return 0;
}


/*

Testing for romcontent_reader.h
- check if the romcontent translator was working as intended and translating 
- everything in the correct list
- checked all edge cases

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <rom-content-file>\n", argv[0]);
        return 1;
    }

    const char *filename = argv[1];
    size_t content_size = 0;

    uint32_t *content = read_content(filename, &content_size);
    if (!content) {
        fprintf(stderr, "Failed to read ROM content or is Empty\n");
        return 1;
    }

    printf("ROM content loaded successfully\n");
    printf("Number of entries: %zu\n\n", content_size);

    for (size_t i = 0; i < content_size; i++) {
        printf("[%4zu] 0x%08X (%u)\n",
               i,
               content[i],
               content[i]);
    }

    free(content);
    return 0;
}



Testing for request_reader.h
- check if the request translator is working as intended and translating 
- everything in the correct list
- checked all edge cases

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <csv-file>\n", argv[0]);
        return 1;
    }

    size_t num_requests;
    Request *requests = read_csv(argv[1], &num_requests);

    printf("Parsed %zu requests\n", num_requests);

    for (size_t i = 0; i < num_requests; i++) {
        printf(
            "[%zu] addr=0x%08X data=0x%08X w=%u user=%u wide=%u\n",
            i,
            requests[i].addr,
            requests[i].data,
            requests[i].w,
            requests[i].user,
            requests[i].wide
        );
    }

    free(requests);
    return 0;
}

I have decided to use my old project in GRA Summer Semester 2025 which was about caches.
I have not copied anything other than the structure as I have to work on this project alone.
It provided me with a good idea of what to do and where to implement what. This can be shown 
through my commit history. Thanky you :)

*/