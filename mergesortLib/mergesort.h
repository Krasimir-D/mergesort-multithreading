#pragma once

#include <iostream>
#include <cstdint>
#include <cstring>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <future>
#include <atomic>
#include "ThreadPool.h"

enum class ServerStatus
{
    SUCCESS = 0,
    INVALID_PTR_ARG = 1,
    INVALID_THREAD_ARG = 2,
    FAILED_ALLOC = 3,
    FAILED_SYS_CALL = 4,
};

ServerStatus mergesortMT(int* const arr, uint32_t arrSize, uint32_t reqThread, ThreadPool& pool);
ServerStatus mergesortCore(int* const arr, uint32_t arrSize, uint32_t reqThreads, ThreadPool& pool, std::atomic<uint32_t>& perClientThreadCounter);