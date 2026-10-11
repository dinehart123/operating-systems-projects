#ifndef ROBOT_H
#define ROBOT_H

#include <queue>

//robot struct (want all fields to be publicly accessible as its simpler and easier
//and it acts more as a collection of data than object to have actions since the sheduling program handles them)
//give each robot an id, a schedule of legs, then track its charge minutes, delivery minutes, and shift time
struct Robot{
    int id;
    std::queue<int> legs;

    int chargeMinutes;
    int deliveryMinutes;
    int shiftTime;

};


#endif