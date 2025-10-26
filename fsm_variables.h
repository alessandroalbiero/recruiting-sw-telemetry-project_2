#pragma once
#include <atomic>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <string>

#define IDLE 1
#define RUN 2
extern std::queue<std::string> message_queue;
extern std::mutex queue_mutex;
extern std::condition_variable queue_cv;
extern std::atomic<bool> thread_finished;
extern std::atomic<int> state;

