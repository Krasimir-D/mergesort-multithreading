#pragma once

#include <vector>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <functional> 
#include <future>

class ThreadPool
{
public:
    ThreadPool(std::size_t nr_threads = std::thread::hardware_concurrency());
    ~ThreadPool();

    template<typename F, typename... Args>
    inline auto enqueue(F&& f, Args&&... args) -> std::future<decltype(f(args...))>
    {
        auto func = std::bind(std::forward<F>(f), std::forward<Args>(args)...); // partially apply function
        auto encapsulated_ptr =
            std::make_shared<std::packaged_task<decltype(f(args...))()>>(func);
        
        std::future<std::result_of_t<F(Args...)>> future_object = encapsulated_ptr->get_future();
        {
            std::unique_lock<std::mutex> lock(mutex);
            queue.emplace([encapsulated_ptr](){
              (*encapsulated_ptr)();  
            });
        }
        cv.notify_one();
        return future_object;
    }

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
    ThreadPool(ThreadPool&) = delete;

private:
    std::vector<std::thread> workers;
    std::mutex mutex;
    std::condition_variable cv;
    std::queue<std::function<void()>> queue;
    void worker();
    bool stop;    
};