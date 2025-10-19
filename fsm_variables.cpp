#include "fsm_variables.h"

std::atomic<bool> idle_or_run = ATOMIC_VAR_INIT(false);
std::queue<char *> message_queue;
std::mutex queue_mutex;
std::condition_variable queue_cv;
std::atomic<bool> stop = ATOMIC_VAR_INIT(false);

void message_logger(char *message)
{
}

void message_parser(char *message)
{
}
