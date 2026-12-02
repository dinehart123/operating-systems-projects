#include <iostream>
#include <vector>

#include "tlb.h"

const int MRA_SIZE = 8;

//serches a given vector for matching vpn and valid mapping, returns its index in the given vector
int search_tlb(const std::vector<TLB_Entry>& tlb_list, unsigned int vpn){
    int index = -1;
    for(int i = 0; i < tlb_list.size(); i++){
        if(tlb_list[i].valid && tlb_list[i].vpn == vpn){
            index = i;
            break;
        }
    }
    return index;
}


//intializes the TLB
void initializeTLB(TLB* tlb, int capacity){
    if(tlb == NULL){
        std::cerr << "Invalid TLB\n";
        return;
    }

    tlb->capacity = capacity;
    tlb->timer = 0;
    tlb->entries.clear();
    tlb->most_recently_accessed_list.clear();
    // if(tlb->capacity < MRA_SIZE){
    //     MRA_SIZE = tlb->capacity;
    // }

}

//searches for TLB for a cache with a matching VPN
bool lookupTLB(TLB* tlb, unsigned int vpn, unsigned int &ppn){
    if(tlb == NULL){
        std::cerr << "Invalid TLB lookup\n";
        return false;
    }

    int index = search_tlb(tlb->entries, vpn);
    if(index == -1){
        return false;
    }
    else{
        ppn = tlb->entries[index].ppn;        
        //if found update the timer, since we just accessed it
        //also update the value in most recently access list
        tlb->timer = tlb->timer + 1;
        tlb->entries[index].access_time = tlb->timer;
        updateMRA(tlb, vpn, tlb->entries[index].ppn);
        return true;
    }
}

//insert a value into the TLB
void insertTLB(TLB* tlb, unsigned int vpn, unsigned int ppn){
    if(tlb == NULL || tlb->capacity <= 0){
        return;
    }

    //if there already exists this value just update it
    int existingIndex = search_tlb(tlb->entries, vpn);
        if(existingIndex != -1){
            tlb->timer = tlb->timer + 1;
            tlb->entries[existingIndex].ppn = ppn;
            tlb->entries[existingIndex].access_time = tlb->timer;
            updateMRA(tlb, vpn, ppn);

            return;
        }

    //if the tlb is full, find the oldest one to evict
    if(tlb->entries.size() >= tlb->capacity){
        int oldIndex = OldestPage(tlb);
        if(oldIndex >= 0){
            unsigned int oldVPN = tlb->most_recently_accessed_list[oldIndex].vpn;
            removeTLBEntry(tlb, oldVPN);
        }
    }

    tlb->timer = tlb->timer + 1;
    //create new TLB_Entry with correct values
    TLB_Entry newCache;
    newCache.access_time = tlb->timer;
    newCache.ppn = ppn;
    newCache.vpn = vpn;
    newCache.valid = true;

    tlb->entries.push_back(newCache);
    updateMRA(tlb, vpn, ppn);
}

//update the most recentlt accessed list
void updateMRA(TLB* tlb, unsigned int vpn, unsigned int ppn){
    if(tlb == NULL){
        std::cerr << "Invalid TLB\n";
        return;
    }    

    int index = search_tlb(tlb->most_recently_accessed_list, vpn);


    if(index != -1){
        //if index is valid, update ppn and access time
        tlb->most_recently_accessed_list[index].ppn = ppn;
        tlb->most_recently_accessed_list[index].access_time = tlb->timer;
        return;
    }

    if(tlb->most_recently_accessed_list.size() >= MRA_SIZE){
        //if MRA is full we need to find a value to evict
        int oldIndex = OldestPage(tlb);
        if(oldIndex >= 0){
            tlb->most_recently_accessed_list.erase(tlb->most_recently_accessed_list.begin() + oldIndex);
        }
    }
    //if the value isn't already in the MRA lsit we need to create it
    TLB_Entry recentPage;
    recentPage.vpn = vpn;
    recentPage.ppn = ppn;
    recentPage.access_time = tlb->timer;
    recentPage.valid = true;
    
    tlb->most_recently_accessed_list.push_back(recentPage);

    return;
}

//finds oldest page to evict by comparing access times so see who has the smallest (aka oldest) one
int OldestPage(TLB* tlb){
    if(tlb == NULL || tlb->most_recently_accessed_list.size() == 0){
        return -1;
    }

    int index = 0;
    //loops through tlb and returns index of tlb entry with the smallest (oldest accessed time)
    for(int i = 0; i < tlb->most_recently_accessed_list.size(); i++){
        if(tlb->most_recently_accessed_list[i].access_time < tlb->most_recently_accessed_list[index].access_time){
            index = i;
        }
    }
    return index;

}

//erases Entry from both MRA vector and Entry Vector
void removeTLBEntry(TLB* tlb, unsigned int vpn){
    if(tlb == NULL){
        std::cerr << "Invalid TLB remove\n";
        return;
    }
    
    //remove from entries vector
    for(int i =0; i < tlb->entries.size(); i++){
        if(tlb->entries[i].vpn == vpn){
            tlb->entries.erase(tlb->entries.begin() + i);
            break;
        }
    }

    //remove from MRA (most recently accessed) vector
    for(int i =0; i < tlb->most_recently_accessed_list.size(); i++){
    if(tlb->most_recently_accessed_list[i].vpn == vpn){
        tlb->most_recently_accessed_list.erase(tlb->most_recently_accessed_list.begin() + i);
        break;
    }
    }
    return;

}