#include <limits>
#include <iostream>
#include <cstdint>
#include <cstring>
#include <string>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <random>
#include <chrono>

static constexpr uint16_t PORT = 9090;
static constexpr const char* SERVER_IP = "127.0.0.1";

// Same recvAll/sendAll helpers as server
bool recvAll(int sockfd, void* buf, size_t n);
bool sendAll(int sockfd, const void* buf, size_t n);

int main(int argc, char* argv[])
{
    uint32_t arrSize = 0;
    uint32_t reqThreads = 0;

    bool benchmark = (argc == 4 && std::string(argv[1]) == "--benchmark");
    if (benchmark)
    {
        arrSize = static_cast<uint32_t>(std::stoul(argv[2]));
        reqThreads = static_cast<uint32_t>(std::stoul(argv[3]));
    }
    else 
    {
        while (0 == arrSize)
        {
            std::cout << "Enter array size: ";
            std::cin >> arrSize;    
        }    
        
        while (0 == reqThreads)
        {
            std::cout << "Enter count for threads of execution: ";
            std::cin >> reqThreads;        
        }
    }

    int* arr = new (std::nothrow) int[arrSize]{};
    if (nullptr == arr)
    {
        std::cout << "Unable to allocate memory. Terminate";
        return 1;
    }

    if (benchmark)
    {
        // generate random array
        std::mt19937 rng(std::chrono::steady_clock::now().time_since_epoch().count());
        std::uniform_int_distribution<int> dist(-1000000, 1000000);
        for (uint32_t i = 0; i < arrSize; ++i)
            arr[i] = dist(rng);
        std::cout << "Sorting " << arrSize << " elements with " << reqThreads << " threads...\n";
    }
    else
    {
        std::cout << "Enter array" << std::endl;
        for (uint32_t i = 0; i < arrSize; ++i)
        {
            while (!(std::cin >> arr[i]))
            {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "Invalid input, enter an array of integers ONLY" << std::endl;
            }
        }
    }

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) { perror("socket"); return 1; }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    inet_pton(AF_INET, SERVER_IP, &serverAddr.sin_addr);

    if (connect(sockfd, reinterpret_cast<sockaddr*>(&serverAddr), sizeof(serverAddr)) < 0)
    {
        perror("connect");
        close(sockfd);
        return 1;
    }

    uint32_t netArrSize = htonl(arrSize);
    uint32_t netReqThreads = htonl(reqThreads);
    sendAll(sockfd, &netArrSize, sizeof(netArrSize));
    sendAll(sockfd, &netReqThreads, sizeof(netReqThreads));

    for (uint32_t i = 0; i < arrSize; ++i)
        arr[i] = htonl(arr[i]);
    sendAll(sockfd, arr, arrSize * sizeof(int));

    uint32_t respSize = 0;
    recvAll(sockfd, &respSize, sizeof(respSize));
    respSize = ntohl(respSize);

    int* sorted = new (std::nothrow) int[respSize];
    if (nullptr == sorted)
    {
        return 1; // do something
    }
    recvAll(sockfd, sorted, respSize * sizeof(int));

    for (uint32_t i = 0; i < respSize; ++i)
        sorted[i] = ntohl(sorted[i]);

    // 5. Print result
    std::cout << "Sorted: ";
    for (uint32_t i = 0; i < respSize; ++i)
        std::cout << sorted[i] << " ";
    std::cout << std::endl;

    delete[] sorted;
    close(sockfd);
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