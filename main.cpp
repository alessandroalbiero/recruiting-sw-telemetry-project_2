#include <stdio.h>
#include <iostream>
#include <thread>
#include <atomic>
#include <fsm_variables.h>
#include <receiver_thread.h>
#include <queue>
#include <string>
#include <fstream>
#include <ctime>
#include <iomanip>

extern "C"
{
#include "fake_receiver.h"
}

#define IDLE 1
#define RUN 2

int state;
int sessions = 1;

bool message_contoller(char *message)
{

    if (!strcmp(message, "0A0#6601") || !strcmp(message, "0A0#FF01"))
    {
        state = RUN;
        return true;
    }

    if (!strcmp(message, "0A0#66FF"))
    {
        state = IDLE;
        return true;
    }

    return false;
}

void write_message(std::ofstream &o)
{
    std::unique_lock<std::mutex> lock(queue_mutex);

    queue_cv.wait(lock, []
                  { return !message_queue.empty(); });

    char *m = message_queue.front();

    if (stop.load())
    {
        o.close();
        lock.unlock();
        delete[] m;
        return;
    }

    int prev_state = state;

    auto now = std::chrono::system_clock::now();
    std::time_t timestamp = std::chrono::system_clock::to_time_t(now);
    auto precision_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    o << std::put_time(std::localtime(&timestamp), "%Y-%m-%d %H:%M:%S") << "." << std::setfill('0') << std::setw(3) << precision_ms.count() << "  " << m << std::endl;

    message_queue.pop();
    lock.unlock();

    if (message_contoller(m) && state != prev_state)
    {
        o.close();
        sessions += 1;
    }

    delete[] m;
}

const char *filename = "candump.log";

int main(void)
{
    int isOpen = open_can(filename);

    if (isOpen == -1)
    {
        perror("Error on opening");
        return 50;
    }

    std::thread rc(thread_operations);

    state = IDLE;

    while (!stop.load())
    {

        if (state == IDLE)
        {
            std::unique_lock<std::mutex> lock(queue_mutex);

            queue_cv.wait(lock, []
                          { return !message_queue.empty(); });

            if (stop.load())
            {
                break;
            }

            char *m = message_queue.front();
            message_queue.pop();

            message_contoller(m);

            delete[] m;
        }

        else
        {
            std::string name_file_session = "session-" + std::to_string(sessions) + ".log";
            std::ofstream log_file(name_file_session, std::ios::app);

            if (!log_file.is_open())
            {
                std::cout << "Error: impossible to open the file!" << std::endl;
                return 50;
            }

            while (state == RUN)
            {
                write_message(log_file);
            }
        }
    }

    rc.join();

    return 0;
}