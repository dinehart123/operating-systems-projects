#ifndef SHARED_H
#define SHARED_H

#include <queue>
#include <pthread.h>
#include <semaphore.h>
#include "car_assembly.h"
#include <string>

const int BODY_QUEUE_SIZE = 16;
const int PAINT_QUEUE_SIZE = 10;
const int SEDANS_MAX = 12;
const int SUVS_MAX = 6;

//shared data for first conveyor
struct BodyConveyor{
    std::queue<BodyType> bodies_queue;

    unsigned int count[BodyTypeN];      //counts bodies currently on the conveyors (goes up and down)
    unsigned int produced[BodyTypeN];   //counts overall cars produced
    
    int totalProduced;
    int producersFinished;

    pthread_mutex_t mutex;
    pthread_cond_t not_empty;
    pthread_cond_t not_full;

};


//shared data for the paint conveyor
struct PaintConveyor{
    std::queue<std::string> paint_queue;

    unsigned int consumed[PaintRobotTypeN][BodyTypeN];  //records what type of car each type of paint robot completed
    int totalFinished;


    pthread_mutex_t mutex;
    pthread_cond_t not_empty;
    pthread_cond_t not_full;

};

//overall shared data
struct Shared_Data{
    int productionLimit;

    int sedan_time;
    int suv_time;
    int aqua_time;
    int primer_time;
    int finish_time;


    BodyConveyor bodyConveyor;
    PaintConveyor paintConveyor;

    sem_t final_line_finished;
};

//data for individual body production thread
struct BodyProducer{
    Shared_Data* shared;
    BodyType bodytype;
};

//data for individual productions/consumer paint thread
struct PaintRobot{
    Shared_Data* shared;
    PaintRobotType paintRobot;
};

//data for finish thread
struct FinishLine{
    Shared_Data* shared;
};

#endif