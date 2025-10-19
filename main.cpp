#include <stdio.h>
#include <iostream>
#include <thread>
#include <atomic>
#include <fsm_variables.h>
#include <receiver_thread.h>
#include <queue>

extern "C"{
    #include "fake_receiver.h"
}

#define IDLE 1
#define RUN 2

bool state;

void message_contoller(char *message){

    if(message == "0A0#6601" || message == "0A0#FF01"){
        state = RUN;
        return;
    }

    if(message == "0A0#66FF"){
        state = IDLE;
        return;
    }
}

const char *filename = "candump.log";

int main(void){
    int isOpen = open_can(filename);

    if(isOpen == -1){
        perror("Error on opening");
        return 50;
    }

    std::thread rc(thread_operations);

    state = IDLE;

    while(!stop.load()){

        if(state == IDLE){

            std::unique_lock<std::mutex> lock(queue_mutex);

            queue_cv.wait(lock, []{ return !message_queue.empty(); });

            char* m = message_queue.front();

            message_queue.pop();

            message_contoller(m);


        }

        else{
            std::ofstream ;


            while(state == RUN){
                std::unique_lock<std::mutex> lock(queue_mutex);

                queue_cv.wait(lock, []{ return !message_queue.empty(); });

                char* m = message_queue.front();

                message_queue.pop();

                message_contoller(m);


            }



        }
    }

    return 0;
}