#include "ThreadPool.h"
#include <cstdint>

ThreadPool::ThreadPool(std::size_t nr_threads)
    : freeThreads(nr_threads)
{
    stop = false;
    for (size_t i = 0; i < nr_threads; ++i)
    {
        workers.emplace_back(&ThreadPool::worker, this); // implicit "this" argument to ThreadPool::worker()
    }
}

ThreadPool::~ThreadPool()
{
    {
        std::unique_lock<std::mutex> lock(mutex);
        stop = true;
    }
    
    cv.notify_all();
    for (auto& worker : workers)
    {
        worker.join();
    }
}

void ThreadPool::worker() {
    for (;;) {
        std::function<void()> cur_task;
        {
            std::unique_lock<std::mutex> lock(mutex);
            cv.wait(lock, [this]() {
                return stop || !queue.empty();
            });

            if (stop && queue.empty()) 
                break;
            if (queue.empty())
                continue; 

            cur_task = queue.front();
            queue.pop();
        }
        cur_task();
        ++freeThreads;  // an interrupt might occur, in between both lines of code
                        // resulting of running sequentially in edge cases when in reality
                        // a thread is available, however underutilization isn't necessary wrong
    }
} 
