#ifndef PAGETABLE_H
#define PAGETABLE_H

struct PageTable;
struct Map;

struct Level{
    int depth;
    PageTable* pageTable;
    int numEntries;
    bool isLeaf;
    Level** nextLevels;
    Map* maps;

};

struct Map{
    bool valid;
    unsigned int ppn;
};

struct PageTable{
    int levelCount;
    int totalPageTableBits;
    int offsetBits;
    int* levelBits;
    unsigned int* bitMaskArray;
    unsigned int* shiftArray;
    int* entryCount;
    Level* rootNode;
};

unsigned int extractPageNumberFromAddress(unsigned virtualAddress, unsigned int mask, unsigned int shift);

Map* lookup_vpn2ppn(PageTable *pageTable, unsigned int virtualAddress);

void insert_vpn2ppn(PageTable *pageTable, unsigned int virtualAddress, unsigned int ppn);

PageTable* createPageTable(int levelCount, int* levelBits);

void destroyPageTable(PageTable* pagetable);

unsigned int countPageTableEntries(PageTable* pageTable);


#endif