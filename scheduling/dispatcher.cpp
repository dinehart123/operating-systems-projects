#include <queue>
#include <deque>
#include <vector>
#include <algorithm>

#include "dispatcher.h"
#include "robot.h"
#include "log.h"


// updates every robots (regarless fo which, unless you are finished) shift passed in time arguments
void elapsed_shift_time(DispatcherData* data, unsigned int time){
    for(Robot& robots : data->robots){
        if(!robots.legs.empty()){   //if shift is not over increment
            robots.shiftTime += time;
        }   
    }
}

// handles robots on the road by updating their time 1 by 1 (1 by 1 to ensure it is stable)
void update_road_time(std::deque<Robot*>& road_queue, std::queue<Robot*>& dock_queue, int x){

        for(int i = 0; i < x; i++){
            //create iterator iterate the road_queue but also 
            //to find location of robot if it finishes since we will be 
            //erasing (shorting the deque) it as we traverse it
            auto iterator = road_queue.begin();
            while(iterator != road_queue.end()){
                Robot* r = *iterator;
                r->legs.front() -=1;
                r->deliveryMinutes += 1;
                if(r->legs.front() == 0){
                    r->legs.pop();
                    dock_queue.push(r);
                    iterator = road_queue.erase(iterator);
                }
                else{
                    ++iterator;
                }


            }
    }
}

//handles fcfs processing
void* fcfs_thread(void *arguments){
    //create queues and intialized dock queue
    DispatcherData* data = static_cast<DispatcherData*>(arguments);

    std::queue<Robot*> dock_queue;
    std::deque<Robot*> road_queue;
    std::vector<Robot*> finished_list;

    for(Robot& robots : data->robots){
        dock_queue.push(&robots);
    }

    //run program while either queue has robots
    while(!(dock_queue.size() == 0 && road_queue.size() == 0)){
        //make sure dock queue has robot to charge
        if(dock_queue.size() > 0){
            Robot* current = dock_queue.front();

    
            //update currents chargetime,, update everyones shift time & road time, 
            //remove charge leg from robots schedule, and remove it from the charging dock
            int time = current->legs.front();
            current->chargeMinutes += time;
            elapsed_shift_time(data, time);
            update_road_time(road_queue, dock_queue, time);
            current->legs.pop();
            dock_queue.pop();


            //if robot finishes final charge, log it and add to finished list (stable)
            //if not add to road queue and log its charge 
            if(current->legs.empty()){
                log_charge_leg(current->id, current->chargeMinutes, current-> deliveryMinutes, current->shiftTime, SHIFT_COMPLETE);
                finished_list.push_back(current);
            }
            //if not done log it
            //and put in road queue
            else{
                log_charge_leg(current->id, current->chargeMinutes, current-> deliveryMinutes, current->shiftTime, DEPART_DELIVERY);
                road_queue.push_back(current);
            }
        }
        //if nothing in dock queue update road queue
        else{
            update_road_time(road_queue, dock_queue, 1);
            elapsed_shift_time(data,1);
        }

    }

    //prints completion info
    //calcualte queue time as shift time - (delivery minutes + charge minutes)
    for(Robot* robot : finished_list){
        int queue_time = robot->shiftTime - robot->deliveryMinutes - robot->chargeMinutes;
        log_robot_completion(robot->id,robot->shiftTime, queue_time);
    }
    //change finished bool to avoid using pthread_join
    data->finished = true;


    return nullptr;
}

//handles round robin process
void* rr_thread(void *arguments){
    //creates queue and intialzies dock queue
    DispatcherData* data = static_cast<DispatcherData*>(arguments);

    std::queue<Robot*> dock_queue;
    std::deque<Robot*> road_queue;
    std::vector<Robot*> finished_list;

    for(Robot& robots : data->robots){
        dock_queue.push(&robots);
    }

    //create variable to track if its fisnihed charge/reached charge limit
    bool finished_charged =  false;

    //run program either queues have robots
    while(!(dock_queue.size() == 0 && road_queue.size() == 0)){
        //check if dock queue has a robot
        if(dock_queue.size() > 0){
            Robot* current = dock_queue.front();
            
            int time = current->legs.front();

            //if charge limit NOT reached
            //updated current robot charge time, everyones shift time who is still working
            //update road queue times, remove leg from current's schedule, remove robot from charge dock
            //correctd finished variable
            if(time <= data->chargeLimit){
                current->chargeMinutes += time;
                elapsed_shift_time(data, time);
                update_road_time(road_queue, dock_queue, time);
                current->legs.pop();
                dock_queue.pop();
                finished_charged = true;
            }
            //if charge limit reached
            //updated current robot charge time by charge limit, everyones shift time who is still working by charge limit
            //update road queue times, remove leg from current's schedule, remove robot from charge dock and put at the end of the queue
            //correct finished variable
            else{
                time = data->chargeLimit;
                current->chargeMinutes += time;
                elapsed_shift_time(data, time);
                update_road_time(road_queue, dock_queue, time);
                current->legs.front() -= data->chargeLimit;
                dock_queue.pop();     
                dock_queue.push(current);   
                finished_charged = false;        
            }
        
            //if robot finishes shift log it and put it in finished_list
            if(current->legs.empty()){
                log_charge_leg(current->id, current->chargeMinutes, current-> deliveryMinutes, current->shiftTime, SHIFT_COMPLETE);
                finished_list.push_back(current);
            }
            //if not done log based off delivery or carge limit
            //if finished charging put in road queue
            else{
                if(finished_charged){
                    log_charge_leg(current->id, current->chargeMinutes, current-> deliveryMinutes, current->shiftTime, DEPART_DELIVERY);
                    road_queue.push_back(current);
                }
                else{
                    log_charge_leg(current->id, current->chargeMinutes, current-> deliveryMinutes, current->shiftTime, CAP_REACHED);

                }
            }
        }
        //if nothing in dock queue update road queue
        else{
            update_road_time(road_queue, dock_queue, 1);
            elapsed_shift_time(data,1);
        }
    }

    //prints completion info
    //calcualte queue time as shift time - (delivery minutes + charge minutes)
    for(Robot* robot : finished_list){
        int queue_time = robot->shiftTime - robot->deliveryMinutes - robot->chargeMinutes;
        log_robot_completion(robot->id,robot->shiftTime, queue_time);
    }

    data->finished =  true;

    return nullptr;
}