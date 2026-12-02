#ifndef TLB_H
#define TLB_H

#include <vector>
#include <algorithm>

struct TLB_Entry{
    unsigned int vpn;
    unsigned int ppn;
    unsigned int access_time;
    bool valid;
};

struct TLB{
    int capacity;
    unsigned int timer;
    std::vector<TLB_Entry> entries;
    std::vector<TLB_Entry> most_recently_accessed_list;
};

void initializeTLB(TLB* tlb, int capacity); 
bool lookupTLB(TLB* tlb, unsigned int vpn, unsigned int &ppn);
void insertTLB(TLB* tlb, unsigned int vpn, unsigned int ppn);
void updateMRA(TLB* tlb, unsigned int vpn, unsigned int ppn);
int OldestPage(TLB* tlb);
void removeTLBEntry(TLB* tlb, unsigned int vpn);






#endif