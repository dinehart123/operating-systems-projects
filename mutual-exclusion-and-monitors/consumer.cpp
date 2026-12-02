#include "log.h"
#include "consumer.h"
#include "shared.h"
#include "pthread.h"
#include "unistd.h"

#include <string>


//handles teh final lines consumption
void* finish_line(void* arguments){
    FinishLine* args = static_cast<FinishLine*>(arguments);

    Shared_Data* settings = args->shared;
    PaintConveyor& paintConveyor = settings->paintConveyor; 

    int consumption_time = settings->finish_time;

    while(true){
        //try to get ahold of paint conveyor mutex each iteration
        pthread_mutex_lock(&paintConveyor.mutex);

        //while theres no bodies in the queue, but theres still production to do, wait until a painted car is added
        while(paintConveyor.paint_queue.empty() && paintConveyor.totalFinished < settings->productionLimit){
            pthread_cond_wait(&paintConveyor.not_empty, &paintConveyor.mutex);
        }


        // if we finished production signal sempahore for main
        if(paintConveyor.totalFinished >= settings->productionLimit){
            pthread_mutex_unlock(&paintConveyor.mutex);
            sem_post(&settings->final_line_finished);
            return nullptr;
        }


        //remove oldest car from paint conveyor and update total finished
        std::string car = paintConveyor.paint_queue.front();
        paintConveyor.paint_queue.pop();
        paintConveyor.totalFinished++;

        log_removed_paintedbody(car.c_str(),paintConveyor.paint_queue.size(), paintConveyor.totalFinished);

        //signal that the conveyor is not full anymore (if it even was) because we consumed a car
        //unock mutexon conveyor
        pthread_cond_signal(&paintConveyor.not_full);
        pthread_mutex_unlock(&paintConveyor.mutex);


        //sleep to simu;ated consumption time
        usleep(consumption_time * 1000);
    }
    
}