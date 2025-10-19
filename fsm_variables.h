#pragma once
#include <atomic>
#include <queue>
#include <mutex>
#include <condition_variable>

extern std::atomic<bool> idle_or_run;
extern std::queue<char *> message_queue;
extern std::mutex queue_mutex;
extern std::condition_variable queue_cv;
extern std::atomic<bool> stop = false;
