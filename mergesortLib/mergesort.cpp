#include "mergesort.h"

ServerStatus mergesortMT(int* const arr, uint32_t arrSize, const uint32_t reqThreads, ThreadPool& pool)
{
    if (nullptr == arr)
    {
        std::cout << "arr is nullptr" << std::endl;
        return ServerStatus::INVALID_PTR_ARG;
    }
    
    if (0 == reqThreads)
    {
        std::cout << "Invalid argument provided. Requested 0 work threads." << std::endl;
        return ServerStatus::INVALID_THREAD_ARG;
    }   
    
    std::atomic<uint32_t> perClientThreadCounter{1};
    return mergesortCore(arr, arrSize, reqThreads, pool, perClientThreadCounter);
}

ServerStatus mergesortCore(int* const arr, uint32_t size, const uint32_t reqThreads, ThreadPool& pool, std::atomic<uint32_t>& perClientThreadCounter)
{
    if (1 >= size)
        return ServerStatus::SUCCESS;
        
    uint32_t sizeLeft = size / 2;
    int* arrLeft = new (std::nothrow) int[sizeLeft];
    if (nullptr == arrLeft)
        return ServerStatus::FAILED_ALLOC;
    memcpy(arrLeft, arr, sizeLeft * sizeof(int));
        
    
    uint32_t sizeRight = size - sizeLeft;
    int* arrRight = new (std::nothrow) int[sizeRight];
    if (nullptr == arrRight)
    {
        delete[] arrLeft;
        return ServerStatus::FAILED_ALLOC;
    }
    memcpy(arrRight, (arr + sizeLeft), sizeRight * sizeof(int));

    ServerStatus leftStatus = ServerStatus::SUCCESS;
    ServerStatus rightStatus = ServerStatus::SUCCESS;

    uint32_t tempThreadCount = perClientThreadCounter.fetch_add(1); // atomical read, modify, write
    if (tempThreadCount < reqThreads)
    {
        auto leftFuture = pool.tryEnqueue([&]() {            
            auto status = mergesortCore(arrLeft, sizeLeft, reqThreads, pool, perClientThreadCounter);
            return status;
        });
        
        if (leftFuture.has_value())
        {
            rightStatus = mergesortCore(arrRight, sizeRight, reqThreads, pool, perClientThreadCounter);
            leftStatus = leftFuture->get();
        }
        else
        {
            // tryEnqueue failed, run sequentially
            leftStatus = mergesortCore(arrLeft, sizeLeft, reqThreads, pool, perClientThreadCounter);
            rightStatus = mergesortCore(arrRight, sizeRight, reqThreads, pool, perClientThreadCounter);
        }
    }
    else
    {
        // run sequentially
        leftStatus = mergesortCore(arrLeft, sizeLeft, reqThreads, pool, perClientThreadCounter);
        rightStatus = mergesortCore(arrRight, sizeRight, reqThreads, pool, perClientThreadCounter);
    }
    // check for errors before merging
    if (ServerStatus::SUCCESS != leftStatus || ServerStatus::SUCCESS != rightStatus)
    {
        delete[] arrLeft;
        delete[] arrRight;
        perClientThreadCounter.fetch_sub(1);
        return (leftStatus != ServerStatus::SUCCESS) ? leftStatus : rightStatus;
    }
    
    uint32_t iter = 0, iterLeft = 0, iterRight = 0;
    while (iterLeft < sizeLeft && iterRight < sizeRight)
    {
        if (arrLeft[iterLeft] <= arrRight[iterRight])
            arr[iter++] = arrLeft[iterLeft++];
        else
            arr[iter++] = arrRight[iterRight++];
    }
    
    if (iterLeft == sizeLeft)
        memcpy((arr + iter), (arrRight + iterRight), (sizeRight - iterRight) * sizeof(int));
    else
        memcpy((arr + iter), (arrLeft + iterLeft), (sizeLeft - iterLeft) * sizeof(int));
        
    delete[] arrLeft;
    delete[] arrRight;
    perClientThreadCounter.fetch_sub(1);
    return ServerStatus::SUCCESS;
}