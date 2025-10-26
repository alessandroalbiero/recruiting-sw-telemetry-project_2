#include "fsm_variables.h"

#define IDLE 1
#define RUN 2
std::queue<std::string> message_queue;
std::mutex queue_mutex;
std::condition_variable queue_cv;
std::atomic<bool> thread_finished{false};
std::atomic<int> state{IDLE};

