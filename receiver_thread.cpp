#include <iostream>
#include <fsm_variables.h>
#include <thread>
#include <chrono>
#include <fstream>
#include <queue>
#include <receiver_thread.h>
#include <string>

extern "C"
{
#include "fake_receiver.h"
}

void thread_operations()
{
    while (true)
    {
        char message[MAX_CAN_MESSAGE_SIZE];
        int received = can_receive(message);
        std::unique_lock<std::mutex> lock(queue_mutex);

        if (received != -1)
        {
            message_queue.push(std::string(message));
            lock.unlock();
            queue_cv.notify_one();
        }
        else
        {
            thread_finished.store(true);
            lock.unlock();
            queue_cv.notify_all();
            std::cout << "Siamo alla fine!" << std::endl;
            break;
        }
    }
}
