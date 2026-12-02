#include <iostream>
#include <unistd.h>
#include <vector>
#include <pthread.h>
#include <atomic>

#include "shared.h"
#include "producer.h"
#include "consumer.h"
#include "log.h"


//returns true when text passed in is a number false otherwise
bool isNumber(const char* text){
    if(text == NULL || text[0] == '\0'){
        return false;
    }
    //loops through characters and checks if its a digit
    for(int i = 0; text[i] != '\0'; i++){
        if(!isdigit(text[i])){
            return false;
        }
    }

    return true;
}

//parses the command line arguments for main
//stores all the configs in settigs to be shared by all the threads
bool parseArguments(int argc, char** argv, Shared_Data &settings){
    opterr = 0;
    optind = 1;
    int option = 0;

    //sets the total productions limit (n), sedan production time (s), suv production time (u)
    //aquacoat production time (a), primer production time (p), anad finish production time (f)
    while((option = getopt(argc, argv, "n:s:u:a:p:f:")) != -1){
        switch(option){
            case 'n':
            if(!isNumber(optarg) || atoi(optarg) <= 0){
                std::cerr << "Invalid production limit \n";
                return false;
            }
            settings.productionLimit = atoi(optarg);
            break;

            case 's':
            if(!isNumber(optarg) || atoi(optarg) < 0){
                std::cerr << "Invalid sedan production time \n";
                return false;
            }
            settings.sedan_time = atoi(optarg);
            break;

            case 'u':
            if(!isNumber(optarg) || atoi(optarg) < 0){
                std::cerr << "Invalid suv production time \n";
                return false;
            }
            settings.suv_time = atoi(optarg);
            break;

            case 'a':
            if(!isNumber(optarg) || atoi(optarg) < 0){
                std::cerr << "Invalid aquacoat production time \n";
                return false;
            }
            settings.aqua_time = atoi(optarg);
            break;

            case 'p':
            if(!isNumber(optarg) || atoi(optarg) < 0){
                std::cerr << "Invalid primer production time \n";
                return false;
            }
            settings.primer_time = atoi(optarg);
            break;            

            case 'f':
            if(!isNumber(optarg) || atoi(optarg) < 0){
                std::cerr << "Invalid finish production time \n";
                return false;
            }
            settings.finish_time = atoi(optarg);
            break;

            default:
            std::cerr << "Arguments invalid";
            return false;
        }

    }
    return true;
}

//intializes the shared data struct
void intializeSettings(Shared_Data &settings){
    //default production times and limit
    settings.sedan_time = 0;
    settings.suv_time = 0;
    settings.aqua_time = 0;
    settings.primer_time = 0;
    settings.finish_time = 0;

    settings.productionLimit = 100;

    //intializes body conveyor to empty
    for(int i = 0; i < BodyTypeN; i++){
        settings.bodyConveyor.count[i] = 0;
        settings.bodyConveyor.produced[i] = 0;
    }

    settings.bodyConveyor.totalProduced = 0;
    settings.bodyConveyor.producersFinished = 0;

    //intialzies paint conveyor to empty
    for(int o = 0; o < PaintRobotTypeN; o++){
        for(int i = 0; i < BodyTypeN; i++){
            settings.paintConveyor.consumed[o][i] = 0;
        }
    }
    settings.paintConveyor.totalFinished = 0;



    //intialize mnitor for body conveyor
    pthread_mutex_init(&settings.bodyConveyor.mutex, nullptr);
    pthread_cond_init(&settings.bodyConveyor.not_empty, nullptr);
    pthread_cond_init(&settings.bodyConveyor.not_full, nullptr);

    //intializes mutex for paint conveyor
    pthread_mutex_init(&settings.paintConveyor.mutex, nullptr);
    pthread_cond_init(&settings.paintConveyor.not_empty, nullptr);
    pthread_cond_init(&settings.paintConveyor.not_full, nullptr);

    //intializing the final line semphaore
    sem_init(&settings.final_line_finished,0,0);



}

int main (int argc, char** argv){
    Shared_Data settings;
    intializeSettings(settings);

    if(!parseArguments(argc, argv, settings)){
        return 1;
    }

    //intializing the thread and configuring the arguments for the threads function
    pthread_t sedan_producer_thread;
    BodyProducer sedan_config;
    sedan_config.bodytype = Sedan;
    sedan_config.shared = &settings;

    pthread_t suv_producer_thread;
    BodyProducer suv_config;
    suv_config.bodytype = SUV;
    suv_config.shared = &settings;

    pthread_t aquacoater_thread;
    PaintRobot aqua_config;
    aqua_config.paintRobot = AquaCoat;
    aqua_config.shared = &settings;

    pthread_t primer_thread;
    PaintRobot primer_config;
    primer_config.paintRobot = PrimeSpray;
    primer_config.shared = &settings;

    pthread_t finisher_thread;
    FinishLine finish_config;
    finish_config.shared = &settings;


    //creating/running the threads with the args we just configed
    pthread_create(&sedan_producer_thread, NULL, bodyProducer, (void*)&sedan_config);
    pthread_create(&suv_producer_thread, NULL, bodyProducer, (void*)&suv_config);
    pthread_create(&aquacoater_thread, NULL, paintRobot, (void*)&aqua_config);
    pthread_create(&primer_thread, NULL, paintRobot,(void*)&primer_config);
    pthread_create(&finisher_thread, NULL, finish_line,(void*)&finish_config);

    //wait until final line has finished before joining all threads
    sem_wait(&settings.final_line_finished);


    //Rejoin all threads
    pthread_join(sedan_producer_thread,NULL);
    pthread_join(suv_producer_thread,NULL);
    pthread_join(aquacoater_thread,NULL);
    pthread_join(primer_thread,NULL);
    pthread_join(finisher_thread,NULL);


    //create array of pointers each holding the paint type and # of bdoies it consumed 
    unsigned int* consumed[PaintRobotTypeN];
    
    for(int i = 0; i < PaintRobotTypeN; i++){
        consumed[i] = settings.paintConveyor.consumed[i];
    }

    log_body_history(settings.bodyConveyor.produced, consumed);


    return 0;
}