#ifndef DISPATCHER_H
#define DISPATCHER_H

#include <vector>
#include <string>

#include "robot.h"


//create DispatcherData struct (want all fields to be publicly accessible as its simpler and easier
//and it acts more as a collection of data than object to have actions since the sheduling program handles them)
//has a vector of all robots, string that holds the schedule mode we will be using, chargelimit for round robin
//and finished boolean to avoid pthread_join
struct DispatcherData{
    std::vector<Robot> robots;
    std::string schedulingMode;
    int chargeLimit;
    bool finished;
};


    void* fcfs_thread(void* arg);
    void* rr_thread(void* arg);

#endif