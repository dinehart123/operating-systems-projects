#include <string>
#include "car_assembly.h"
#include "shared.h"
#include "pthread.h"
#include "unistd.h"

#include "log.h"

void* bodyProducer(void* arguments){
    BodyProducer* args = static_cast<BodyProducer*>(arguments);

    Shared_Data* settings = args->shared;
    BodyType type = args->bodytype;
    BodyConveyor& conveyor = settings->bodyConveyor;

    int production_time = 0;
    unsigned int max = 0;

    //depedning on what type this body producer is, set its production time and max production
    if(type == Sedan){
        production_time = settings->sedan_time;
        max = SEDANS_MAX;
    }
    else{
        production_time = settings->suv_time;
        max = SUVS_MAX;
    }

    while(true){
        //sleep to simualte production time
        usleep(production_time * 1000);

        //try to get ahold of the conveyor for the body production each iteration
        pthread_mutex_lock(&conveyor.mutex);

        //while (our type of car is maxed or the queue is full) and there is still production to do
        //wait for a paint robot to consume
        while((conveyor.count[type] >= max || conveyor.bodies_queue.size() >= BODY_QUEUE_SIZE) && conveyor.totalProduced < settings->productionLimit){
            pthread_cond_wait(&conveyor.not_full,&conveyor.mutex);
        }


        //if production is finished release mutex and increment producers finished
        if(conveyor.totalProduced >= settings->productionLimit){
            conveyor.producersFinished++;

            pthread_cond_broadcast(&conveyor.not_empty);
            pthread_cond_broadcast(&conveyor.not_full);

            pthread_mutex_unlock(&conveyor.mutex);
            return nullptr;
        }



        //add a body tot he body conveyor and update the tracking stats
        conveyor.bodies_queue.push(type);
        conveyor.count[type]++;
        conveyor.produced[type]++;
        conveyor.totalProduced++;


        //created body added for log
        BodyAdded car_made;
        car_made.type = type;
        car_made.produced =  conveyor.produced;
        car_made.inQueue = conveyor.count;

        log_added_body(car_made);


        //signal that the body conveyor is not empty 
        //unlock body conveyor mutex 
        pthread_cond_signal(&conveyor.not_empty);
        pthread_mutex_unlock(&conveyor.mutex);

    }

}


void* paintRobot(void* arguments){

    PaintRobot* args = static_cast<PaintRobot*>(arguments);

    Shared_Data* settings = args->shared;
    PaintRobotType paintType = args->paintRobot;

    PaintConveyor& paintConveyor = settings->paintConveyor;
    BodyConveyor& bodyConveyor = settings->bodyConveyor;

    int production_time = 0;

    //set production time depedning on what type of paint robot this thread is
    if(paintType == AquaCoat){
        production_time = settings->aqua_time;
    }
    else{
        production_time = settings->primer_time;
    }

    while(true){
        //try to get ahold of body conveyor mutex
        pthread_mutex_lock(&bodyConveyor.mutex);


        //while there are no bodies on the body conveyor, and production is still happening
        //wait to be signaled that a body has been added to the conveyor
        while(bodyConveyor.bodies_queue.empty() && bodyConveyor.producersFinished < 2){
            pthread_cond_wait(&bodyConveyor.not_empty, &bodyConveyor.mutex);
        }


        //if the body conveyor is empty and all body producers are finished 
        //release mutex on body conveyor and exit
        if(bodyConveyor.bodies_queue.empty() && bodyConveyor.producersFinished == 2){
            pthread_mutex_unlock(&bodyConveyor.mutex);
            return nullptr;
        }

        //get body type of the car first in queue on body conveyor
        BodyType bodyType = bodyConveyor.bodies_queue.front();
        bodyConveyor.bodies_queue.pop();
        bodyConveyor.count[bodyType]--;

        unsigned int bodyQueueRemoval[BodyTypeN];

        for(int i = 0; i < BodyTypeN; i++){
            bodyQueueRemoval[i] = bodyConveyor.count[i];
        }

        //consume the car (save its body and paint type, copy consumed array and count array)
        BodyRemoved car_painted;
        car_painted.consumer = paintType;
        car_painted.type = bodyType;
        car_painted.consumed = paintConveyor.consumed[paintType];
        car_painted.inQueue = bodyQueueRemoval;

        log_removed_body(car_painted);

        //signal that body conveyor is not full 
        //release mutex on body conveyor because we won't be using that anymore
        pthread_cond_signal(&bodyConveyor.not_full);
        pthread_mutex_unlock(&bodyConveyor.mutex);

        //simulate production time
        usleep(production_time * 1000);

        //get lock on paint conveyor because we are going to use it now
        pthread_mutex_lock(&paintConveyor.mutex);


        //record what type fo car was painted what
        paintConveyor.consumed[paintType][bodyType]++;

        //wait until paint conveyor has space for the painted car
        while(paintConveyor.paint_queue.size() >= PAINT_QUEUE_SIZE){
            pthread_cond_wait(&paintConveyor.not_full, &paintConveyor.mutex);
        }

        //create the string of paint type and body type to be printed in logging
        std::string paintedBody = std::string(body_consumerNames[paintType]) + body_producerNames[bodyType];

        //add car to final queue
        paintConveyor.paint_queue.push(paintedBody);

        log_added_paintedbody(paintedBody.c_str(), paintConveyor.paint_queue.size());

        //signal the paint conveyor is not empty and release paint conveyor mutex
        pthread_cond_signal(&paintConveyor.not_empty);
        pthread_mutex_unlock(&paintConveyor.mutex);


    }
}