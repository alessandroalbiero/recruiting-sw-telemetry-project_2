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
    char message[MAX_CAN_MESSAGE_SIZE];

    while (!stop.load())
    {

        int is_received = can_receive(message);

        if (is_received > 0)
        {

            std::unique_lock<std::mutex> lock(queue_mutex);
            
            message_queue.push(message);
            lock.unlock();
            queue_cv.notify_one();

        }
    }
}
