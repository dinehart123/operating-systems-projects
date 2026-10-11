#include <iostream>
#include <pthread.h>
#include <fstream>
#include <sstream>
#include <queue>
#include <unistd.h>

#include "robot.h"
#include "dispatcher.h"
#include "log.h"


// argv example:
// argv[0] = "./chargebay"
// argv[1] = "textfile.txt"
// argv[2] = "-s"
// argv[3] = "stragtegy"
// argv[4] = "-q"
// argv[5] = "number"


int main(int argc, char *argv[]){

    // creating default settings
    std::string strategy = "fcfs";
    int chargeLimit = 2;
    //get filename
    std::string filename = argv[1];


    int option;
    // handling command line arguments
    // set srategy based off -s and chargeLimit off -q
    while((option = getopt(argc, argv, "s:q:")) != -1){
        switch(option){
            case 's':
                strategy = optarg;
                break;

            case 'q':
                chargeLimit = std::atoi(optarg);
                if(chargeLimit <= 0){
                    std::cerr << "Charge cap must be a number and bigger than 0 \n";
                    return 1;
                }
                break;
            }
    }

    std::ifstream input(filename);

    //handling input file, making sure it exists
    if(!input.is_open()){
        std::cerr << "Unable to open <<" << filename << ">>\n";
        return 1;
    }

    //parses the file, creates indivdual robots schedule, creates robot, then adds it to the Robot vector
    int id = 0;
    std::vector<Robot> robots;
    std::string line;
    while(std::getline(input,line)){
        std::stringstream leg_time(line);

        std::queue<int> schedule;
        
        int time;
        //makes individual schedule by parsing number by number and adding them to a queue
        //which the robots will use to track their legs
        while(leg_time >> time){
            if(time <= 0){
                std::cerr << "A leg duration must be bigger than 0";
                return 1;
            }
            std::cout << time << " ";
            schedule.push(time);
        }
        std::cout << "\n";
        //check if legs make sense (i.e. odd number of legs)
        if(schedule.size()%2 != 1){
            std::cerr << "There must be an odd number of legs for each robot";
            return 1;
        }

        //add this robot with its schedule to a vector fo Robots
        robots.push_back(Robot{id,schedule,0,0,0});
        id ++;

    }

    //creates dispatcher data object to be shraed by main and dispather threads
    DispatcherData data {robots,strategy,chargeLimit,false};

    pthread_t dispatcher_thread;

    //calls function based off stratgy
    if(strategy == "fcfs"){
        pthread_create(&dispatcher_thread, nullptr,fcfs_thread, &data);
    }
    else if(strategy == "rr"){
        pthread_create(&dispatcher_thread, nullptr,rr_thread, &data);
    }
    else{
        std::cerr << "Error in strategy reading";
    }

    while(!data.finished){

    }

    return 0;
}
