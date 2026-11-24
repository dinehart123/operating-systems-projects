#include <iostream>
#include <string>
#include <vector>
#include <unistd.h>
#include <cctype>
#include <cstdlib>

#include "pagetable.h"
#include "tlb.h"
#include "log.h"
#include "tracereader.h"

constexpr unsigned int NUM_ADDRESS_BITS = 32;
constexpr unsigned int MAX_PAGE_TABLE_BITS = 28;

struct ProgramSettings{
    // tracePath stores trace file path
    // level bits stores the bits per level
    // numTraces stores the number of cache access to process, -n arguemnt
    // tlbCapacity stores the tlb size ,-c argument
    // mode stores the log mode we are in, -0 argument
    std::string tracePath;
    std::vector<int> levelBits;
    unsigned int numTraces = 0; 
    unsigned int tlbCapacity = 0;
    std::string mode = "summary";
};

//checks if string is all digits
bool isNumber(const char* text){
    if(text == NULL || text[0] == '\0'){
        return false;
    }

    for(int i = 0; text[i] != '\0'; i++){
        if(!isdigit(text[i])){
            return false;
        }
    }

    return true;
}

//checks if mode passed into line args is valid
bool isValidMode(const std::string & mode){
    if(mode == "bitmasks" || mode == "va2pa" || mode == "va2pa_tlb_ptwalk" || mode == "vpn2ppn" || mode == "offset" || mode == "summary"){
        return true;
    }
    return false;
}

//handles command line args
bool parseArguments(int argc, char** argv, ProgramSettings &settings){
    opterr = 0;
    optind = 1;
    int option = 0;

    //set number of traces, tlb capacity, and mode through command line args
    while((option = getopt(argc, argv, "n:c:o:")) != -1){
        switch(option){
            case 'n':
            if(!isNumber(optarg) || atoi(optarg) <= 0){
                std::cerr << "Number of KV-cache accesses must be a number, greater thab 0\n";
                return false;
            }
            settings.numTraces = atoi(optarg);
            break;

            case 'c':
            if(!isNumber(optarg)){
                std::cerr << "TLB capacity must be a number, graeter than or equal to 0\n";
                return false;
            }
            settings.tlbCapacity = atoi(optarg);
            break;

            case 'o':
            settings.mode = optarg;
            if(!isValidMode(settings.mode)){
                std::cerr << "Mode Error\n";
                return false;
            }
            break;
            default:
                std::cerr << "Arguments must be -n, -c, or -o\n";
                return false;

        }
    }

    //exit if you are missing proper arguments
    if(argc - optind < 2){
        std::cerr << "Missing arguments: tracefile and/or page table level bits\n";
        return false;
    }
    settings.tracePath = argv[optind];

    int totalBits = 0;
    //handle errors in command line arguemnts, must satisfy size requirements
    for(int i = optind + 1; i < argc; i++){
        if(!isNumber(argv[i]) || atoi(argv[i]) <= 0){
            std::cerr << "Level " << settings.levelBits.size() << " page table must be at least 1 bit\n";
            return false;
        }
        if(totalBits + atoi(argv[i]) > MAX_PAGE_TABLE_BITS){
            std::cerr << "Too many bits used in page tables\n";
            return false;
        }
        settings.levelBits.push_back(atoi(argv[i]));
        totalBits += atoi(argv[i]);
    }
    return true;
}

int main(int argc, char** argv){
    ProgramSettings settings;
    if(!parseArguments(argc, argv, settings)){
        return EXIT_FAILURE;
    }

    //open file
    FILE* traceFile = std::fopen(settings.tracePath.c_str(),"r");
    if(traceFile == nullptr){
        std::cerr << " Unable to open <<" << settings.tracePath << '>>\n';
        return EXIT_FAILURE;
    }

    //create page table
    PageTable* pageTable = createPageTable(static_cast<int>(settings.levelBits.size()), settings.levelBits.data());

    if(pageTable == nullptr){
        std::cerr << "Unable to create the page table\n";
        std::fclose(traceFile);
        return EXIT_FAILURE;
    }

    TLB tlb;
    initializeTLB(&tlb, settings.tlbCapacity);
    //create tlb
    //log bitmasks
    if(settings.mode == "bitmasks"){
        log_bitmasks(pageTable->levelCount, pageTable->bitMaskArray);

        destroyPageTable(pageTable);
        std::fclose(traceFile);
        return EXIT_SUCCESS;
    }

    //create counters
    unsigned int tlbHits = 0;
    unsigned int pageTableHits = 0;
    unsigned int addressesProcessed = 0;
    unsigned int mappingsCount = 0;

    p2AddrTr addressRecord;

    //while num of address limits hasn't been reached and while theres another address that can be read
    while((settings.numTraces == 0 || addressesProcessed < settings.numTraces) && NextAddress(traceFile, &addressRecord)){

        //get virtual address from trace file
        unsigned int virtualAddress = addressRecord.addr;
        unsigned int offsetMask = (1 << pageTable->offsetBits) - 1;
        //get offset using mask
        unsigned int offset = virtualAddress & offsetMask;

        unsigned int vpn = virtualAddress >> pageTable->offsetBits;
        unsigned int ppn = 0;


        bool tlbHit = lookupTLB(&tlb, vpn, ppn);
        bool pageTableHit = false;

        //if tlb has vpn increase tlb hit counter
        if(tlbHit){
            tlbHits++;
        }
        else{
            //otherwise check the page table
            Map* mapping = lookup_vpn2ppn(pageTable, virtualAddress);
            //if page table hits reuse ppn
            if(mapping != nullptr && mapping->valid){
                ppn = mapping->ppn;
                pageTableHits++;
                pageTableHit = true;
            }
            else{
                //if page table misses, inseart into page table with next ppn
                ppn = mappingsCount;
                insert_vpn2ppn(pageTable, virtualAddress, ppn);
                mappingsCount++;
            }

            insertTLB(&tlb, vpn, ppn);
        }

        //ppn + offset
        unsigned int physicalAddress = (ppn << pageTable->offsetBits) | offset;
        //va2pa mode log
        if(settings.mode == "va2pa"){
            log_virtualAddr2physicalAddr(virtualAddress, physicalAddress);
        }
        // va2pa_tlb_ptwalk mode
        else if(settings.mode == "va2pa_tlb_ptwalk"){
            log_va2pa_TLB_PTwalk(virtualAddress, physicalAddress, tlbHit, pageTableHit);
        }
        //vpn2pnn mode log
        else if(settings.mode == "vpn2ppn"){
            std::vector<unsigned int> pageNumbers(pageTable->levelCount);

            for(int i = 0; i < pageTable->levelCount; i++){
                pageNumbers[i] = extractPageNumberFromAddress(virtualAddress, pageTable->bitMaskArray[i], pageTable->shiftArray[i]);
            }

            log_pagemapping(pageTable->levelCount, pageNumbers.data(), ppn);
        }
        //offset mode log
        else if(settings.mode == "offset"){
            hexnum(offset);
        }
        addressesProcessed++;
    }


    //summary mode log
    if(settings.mode == "summary"){
        unsigned int pageSize = 1 << pageTable->offsetBits;
        log_summary(pageSize, tlbHits, pageTableHits, addressesProcessed, mappingsCount, countPageTableEntries(pageTable));
    }

    }
