#include <stdio.h>
#include <iostream>
#include <thread>
#include <atomic>
#include <queue>
#include <string>
#include <fstream>
#include <ctime>
#include <iomanip>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <unordered_map>
#include <sstream>
#include <set>

#include "fsm_variables.h"
#include <receiver_thread.h>
#include <main_functions.h>

extern "C"
{
#include "fake_receiver.h"
}

int main()
{
    const char *filename = "candump.log";

    if (open_can(filename) == -1)
    {
        perror("Error on opening");
        return 50;
    }

    std::thread rc(thread_operations);
    std::ofstream log_file;
    bool file_open = false;

    while (state.load() == RUN || state.load() == IDLE)
    {
        auto now = std::chrono::system_clock::now();

        std::string m;
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            queue_cv.wait(lock, []
                          { return !message_queue.empty() || thread_finished.load(); });

            if (thread_finished.load())
            {
                break;
            }

            if (!message_queue.empty())
            {
                m = std::move(message_queue.front());
                message_queue.pop();
            }
            else
            {
                break;
            }
        }

        int prec_state = state.load();
        int result = message_contoller(m);
        int act_state = state.load();

        if (prec_state == IDLE and act_state == RUN)
        {
            ++sessions;
            std::string name_file_session = "session-" + std::to_string(sessions) + ".log";
            log_file.open(name_file_session, std::ios::out);
            if (!log_file.is_open())
            {
                std::cerr << "Error: impossible to open the file!" << std::endl;
                return 50;
            }
            file_open = true;
        }

        if (prec_state == RUN && act_state == IDLE && file_open)
        {
            log_file.close();
            file_open = false;
            std::string name_file_session = "session-" + std::to_string(sessions) + ".csv";
            std::ofstream csv_file;
            csv_file.open(name_file_session, std::ios::app);
            csv(csv_file, m_s);
            m_s.clear();
        }

        if (act_state == RUN && file_open)
        {
            uint16_t id_p;
            std::vector<uint16_t> payload_p;
            if (parsing_messages(m, id_p, payload_p) == -1)
            {
                std::cerr << "Payload non valid!";
                continue;
            }

            std::string id = string_payload_id(id_p, payload_p, false);

            std::string payload = string_payload_id(id_p, payload_p, true);

            add_values_message(id, now, m_s);
            write_message_to_file(log_file, id, payload, now);
        }
        else
        {
            uint16_t id;
            std::vector<uint16_t> payload;
            parsing_messages(m, id, payload);
        }

        if (thread_finished.load() && message_queue.empty())
        {
            if (file_open)
            {
                log_file.close();
                std::string name_file_session = "session-" + std::to_string(sessions) + ".csv";
                std::ofstream csv_file;
                csv_file.open(name_file_session, std::ios::app);
                csv(csv_file, m_s);
                std::cout << "File finale chiuso." << std::endl;
            }
            break;
        }
    }
    rc.join();
    close_can();
    std::cout << "Terminato!" << std::endl;

    return 0;
}