#include <cstddef>

#include "pagetable.h"

const int ADDRESS_BITS = 32;

//creates a level of the page table.
Level* createLevel(PageTable* pageTable, int depth){
    Level* level = new Level;
    //intialize default level
    level->depth = depth;
    level->pageTable = pageTable;
    level->numEntries = pageTable->entryCount[depth];
    level->isLeaf = (depth == pageTable->levelCount-1);
    level->nextLevels = NULL;
    level->maps = NULL;

    if(level->isLeaf){
    //checks if level is leaf node, if so it stores mappings to ppns
        level->maps = new Map[level->numEntries];

        for(int i =0; i < level->numEntries; i++){
            level->maps[i].valid = false;
            level->maps[i].ppn = 0;
        }
    }
    else{
    //if not a leaf node it stores pointers to lower levels
        level->nextLevels = new Level*[level->numEntries];
        for(int i = 0; i < level->numEntries; i++){
            level->nextLevels[i] =  NULL;
        }
    }

    return level;
}

//deletes levels recursively
void deleteLevel(Level* level){
    if(level == NULL){
        return;
    }
    if(level->isLeaf){
        //deletes leaf nodes array of Map entries
        delete[] level->maps;
    }
    else{
        //delete all its children first before deleteing itself
        for(int i = 0; i < level->numEntries; i++){
            deleteLevel(level->nextLevels[i]);
        }
        delete[] level->nextLevels;
    }
    delete level;
}

//counts levels recursively
unsigned int countLevelEntries(Level* level){
    if(level == NULL){
        return 0;
    }
    unsigned int total = level->numEntries;
    if(!level->isLeaf){
        //if the level we are on is not a leaf then also count all its children
        for(int i = 0; i < level->numEntries; i++){
            total += countLevelEntries(level->nextLevels[i]);
        }
    }
    return total;
}

//counts all page tables by counting all the roots children  
unsigned int countPageTableEntries(PageTable* pageTable){
    if(pageTable == NULL){
        return 0;
    }
    return countLevelEntries(pageTable->rootNode);

}

//returns the index for a level of the page table using masks and shifts
unsigned int extractPageNumberFromAddress(unsigned virtualAddress, unsigned int mask, unsigned int shift){
    return (virtualAddress & mask) >> shift;
}

//creates page table 
PageTable* createPageTable(int levelCount, int* levelBits){
    PageTable* pageTable = new PageTable;
    //intialize default page table
    pageTable->levelCount = levelCount;
    pageTable->totalPageTableBits = 0;
    pageTable->offsetBits = 0;
    pageTable->rootNode = NULL;
    pageTable->levelBits = new int[levelCount];
    pageTable->shiftArray = new unsigned int[levelCount];
    pageTable->bitMaskArray = new unsigned int[levelCount];
    pageTable->entryCount = new int[levelCount];



    //update page table level bits, and add it up so we can calcualte offset
    for( int i = 0; i < levelCount; i++){
        pageTable->levelBits[i] = levelBits[i];
        pageTable->totalPageTableBits += levelBits[i];
    }

    pageTable->offsetBits = ADDRESS_BITS - pageTable->totalPageTableBits;

    int shift = pageTable->offsetBits;

    //calcuate the shift for this level by starting at the end
    //store shift bits for this level, store # of entries for this level
    //create a mask using the correct # of bits
    //get shift for next level
    for(int i = levelCount - 1; i >=0; i--){
        pageTable->shiftArray[i] = shift;
        pageTable->entryCount[i] = 1 << pageTable->levelBits[i];
        unsigned int mask = (1 << pageTable->levelBits[i])-1;
        pageTable->bitMaskArray[i] = mask << shift;
        shift += pageTable->levelBits[i];

    }

    //create root node after intialize all page table information 
    pageTable->rootNode = createLevel(pageTable,0);
    return pageTable;

}

//deletes page table and frees memory
void destroyPageTable(PageTable* pageTable){
    if(pageTable == NULL){
        return;
    }

    deleteLevel(pageTable->rootNode);
    delete[] pageTable->levelBits;
    delete[] pageTable->bitMaskArray;
    delete[] pageTable->shiftArray;
    delete[] pageTable->entryCount;
    delete pageTable;
}

//searches for physical page mapping for a given virtual address
Map* lookup_vpn2ppn(PageTable* pageTable, unsigned int virtualAddress){
    if(pageTable == NULL || pageTable->rootNode == NULL){
        return NULL;
    }

    Level* currLevel = pageTable->rootNode;
    //begin walk at root node
    for(int i = 0; i < pageTable->levelCount; i++){
        //get the index for your current level
        unsigned int index = extractPageNumberFromAddress(virtualAddress, pageTable->bitMaskArray[i], pageTable->shiftArray[i]);

        if(currLevel->isLeaf){
        //check if leaf node has been mapped before
        //if so return address of valid map if not return NULL
        //signifiying a miss as nothing has been mapped yet
            if(currLevel->maps[index].valid){
                return &currLevel->maps[index];
            }
            return NULL;
        }

        //check if the next level is even created yet
        if(currLevel->nextLevels[index]==NULL){
            return NULL;
        }
        
        //move down to the next level
        currLevel = currLevel->nextLevels[index];
    }
    return NULL;
}

//insert a virtual page to a physical page mapping
void insert_vpn2ppn(PageTable *pageTable, unsigned int virtualAddress, unsigned int ppn){
    if(pageTable == NULL || pageTable->rootNode == NULL){
        return;
    }

    Level* currLevel = pageTable->rootNode;
    //begin 
    for(int i = 0; i < pageTable->levelCount; i++){
        //walk down levels
        unsigned int index = extractPageNumberFromAddress(virtualAddress, pageTable->bitMaskArray[i], pageTable->shiftArray[i]);
        if(currLevel->isLeaf){
            //once you reach end, store ppn in map
            currLevel->maps[index].valid = true;
            currLevel->maps[index].ppn = ppn;
            return;
        }

        //checks if the next level has been created yet
        if(currLevel->nextLevels[index] == NULL){
            currLevel->nextLevels[index] = createLevel(pageTable, i+1);
        }

        //go next level
        currLevel = currLevel->nextLevels[index];
    }

}

