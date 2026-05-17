#include <iostream>
#include <cstdint>
#include <cstring>
#include <thread>
#include <atomic>
#include <future>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <chrono>
#include "mergesort.h"
#include "ThreadPool.h"

static constexpr uint16_t PORT = 9090;
static constexpr int BACKLOG = 5;  // max queued connections

bool recvAll(int sockfd, void* buf, size_t n);
bool sendAll(int sockfd, const void* buf, size_t n);
void handleClient(int clientFd, ThreadPool& pool);

int main()
{
    ThreadPool pool(std::thread::hardware_concurrency());

    int serverFd = socket(AF_INET, SOCK_STREAM, 0);
    if (serverFd < 0)
    {
        perror("socket");
        return 1;
    }

    int opt = 1;
    setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;  // listen on all interfaces
    addr.sin_port = htons(PORT);

    if (bind(serverFd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0)
    {
        perror("bind");
        close(serverFd);
        return 1;
    }

    if (listen(serverFd, BACKLOG) < 0)
    {
        perror("listen");
        close(serverFd);
        return 1;
    }

    std::cout << "Server listening on port " << PORT << std::endl;

    while (true)
    {
        sockaddr_in clientAddr{};
        socklen_t clientLen = sizeof(clientAddr);
        int clientFd = accept(serverFd, reinterpret_cast<sockaddr*>(&clientAddr), &clientLen);

        if (clientFd < 0)
        {
            perror("accept");
            continue;
        }

        std::cout << "Client connected: " << inet_ntoa(clientAddr.sin_addr) << std::endl;

        // this solution isn't focused on supporting many clients
        // its focused on the sorting implementation, hence no ThreadPool here
        std::thread(handleClient, clientFd, std::ref(pool)).detach();                                                        
    }

    close(serverFd);
    return 0;
}


bool recvAll(int sockfd, void* buf, size_t n)
{
    size_t totalRead = 0;
    char* ptr = static_cast<char*>(buf);
    while (totalRead < n)
    {
        ssize_t bytesRead = recv(sockfd, ptr + totalRead, n - totalRead, 0);
        if (bytesRead <= 0)
            return false;
        totalRead += bytesRead;
    }
    return true;
}

bool sendAll(int sockfd, const void* buf, size_t n)
{
    size_t totalSent = 0;
    const char* ptr = static_cast<const char*>(buf);
    while (totalSent < n)
    {
        ssize_t bytesSent = send(sockfd, ptr + totalSent, n - totalSent, 0);
        if (bytesSent <= 0)
            return false;
        totalSent += bytesSent;
    }
    return true;
}

void handleClient(int clientFd, ThreadPool& pool)
{
    uint32_t arrSize = 0;
    uint32_t reqThreads = 0;
    if (!recvAll(clientFd, &arrSize, sizeof(arrSize)))       { close(clientFd); return; }
    if (!recvAll(clientFd, &reqThreads, sizeof(reqThreads))) { close(clientFd); return; }

    arrSize = ntohl(arrSize);
    reqThreads = ntohl(reqThreads);

    std::cout << "Client request: arrSize=" << arrSize 
              << ", reqThreads=" << reqThreads << std::endl;

    int* arr = new (std::nothrow) int[arrSize];
    if (!arr) { close(clientFd); return; }

    if (!recvAll(clientFd, arr, arrSize * sizeof(int)))
    {
        delete[] arr;
        close(clientFd);
        return;
    }

    for (uint32_t i = 0; i < arrSize; ++i)
        arr[i] = ntohl(arr[i]);

    
    auto start = std::chrono::high_resolution_clock::now();
    ServerStatus status = mergesortMT(arr, arrSize, reqThreads, pool);
    auto end = std::chrono::high_resolution_clock::now();
    
    double elapsed_ms = std::chrono::duration<double, std::milli>(end - start).count();
    std::cout << "Sort time: " << elapsed_ms << " ms" << std::endl;

    uint32_t respSize = htonl(arrSize);
    sendAll(clientFd, &respSize, sizeof(respSize));

    for (uint32_t i = 0; i < arrSize; ++i)
        arr[i] = htonl(arr[i]);

    sendAll(clientFd, arr, arrSize * sizeof(int));

    delete[] arr;
    close(clientFd);
    std::cout << "Client handled. Status: " << static_cast<int>(status) << std::endl;
}