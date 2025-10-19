#include <iostream>
#include <fsm_variables.h>
#include <thread>
#include <chrono>
#include <fstream>
#include <queue>
#include <receiver_thread.h>

extern "C"
{
#include "fake_receiver.h"
}

void thread_operations()
{

    while (!stop.load())
    {
        char message[MAX_CAN_MESSAGE_SIZE];

        int is_received = can_receive(message);

        if (is_received > 0)
        {

            std::unique_lock<std::mutex> lock(queue_mutex);
            char *msg_cpy = new char[strlen(message) + 1];
            strcpy(msg_cpy, message);
            message_queue.push(msg_cpy);
            lock.unlock();
            queue_cv.notify_one();
        }
        else
        {
            stop.exchange(true);
            queue_cv.notify_one();
        }
    }
}
