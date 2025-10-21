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

int sessions = 1;

bool message_contoller(const std::string &message)
{

    if (message == "0A0#6601" || message == "0A0#FF01")
    {
        state.store(RUN);
        std::cout << "Nuovo stato : RUN" << std::endl;
        return true;
    }

    if (message == "0A0#66FF")
    {
        state.store(IDLE);
        std::cout << "Nuovo stato : IDLE" << std::endl;
        return true;
    }

    return false;
}

void write_message(std::ofstream &o)
{
    std::unique_lock<std::mutex> lock(queue_mutex);

    queue_cv.wait(lock, []
                  { return !message_queue.empty() || thread_finished.load(); });

    if (message_queue.empty() && thread_finished.load())
        return;

    if (message_queue.empty())
        return;

    std::string m = std::move(message_queue.front());
    message_queue.pop();
    lock.unlock();

    int prev_state = state.load();

    auto now = std::chrono::system_clock::now();
    std::time_t timestamp = std::chrono::system_clock::to_time_t(now);
    std::tm buf;
    localtime_r(&timestamp, &buf);
    auto precision_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    o << std::put_time(&buf, "%Y-%m-%d %H:%M:%S") << "." << std::setfill('0') << std::setw(3) << precision_ms.count() << "  " << m << std::endl;
    o.flush();

    if (message_contoller(m) && state.load() != prev_state)
    {
        ++sessions;
    }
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

    while (!thread_finished.load() || !message_queue.empty())
    {

        if (state.load() == IDLE)
        {

            std::unique_lock<std::mutex> lock(queue_mutex);
            queue_cv.wait(lock, []
                          { return !message_queue.empty() || thread_finished.load(); });

            if (!message_queue.empty())
            {
                std::string m = message_queue.front();
                message_queue.pop();
                lock.unlock();
                message_contoller(m);
            }
            else
            {
                lock.unlock();
            }
        }
        else
        {
            std::string name_file_session = "session-" + std::to_string(sessions) + ".log";
            std::ofstream log_file(name_file_session, std::ios::out);

            if (!log_file.is_open())
            {
                std::cerr << "Error: impossible to open the file!" << std::endl;
                break;
            }
            while (state.load() == RUN && (!thread_finished.load() || !message_queue.empty()))
                write_message(log_file);
            if (log_file.is_open())
                log_file.close();
        }
    }
    if (rc.joinable())
        rc.join();

    close_can();

    std::cout << "Terminato!" << std::endl;

    return 0;
}