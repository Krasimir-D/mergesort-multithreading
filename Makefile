CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -O2 -I. -ImergesortLib -IthreadpoolLib
LDFLAGS  := -lpthread

BUILD_DIR := build

SERVER_OBJS := $(BUILD_DIR)/server.o \
               $(BUILD_DIR)/mergesort.o \
               $(BUILD_DIR)/ThreadPool.o

CLIENT_OBJS := $(BUILD_DIR)/client.o

SERVER := $(BUILD_DIR)/server
CLIENT := $(BUILD_DIR)/client

.PHONY: all clean debug

all: $(BUILD_DIR) $(SERVER) $(CLIENT)

debug: CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -g -I. -ImergesortLib -IthreadpoolLib
debug: all

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(SERVER): $(SERVER_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

$(CLIENT): $(CLIENT_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

$(BUILD_DIR)/server.o: server.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/mergesort.o: mergesortLib/mergesort.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/ThreadPool.o: threadpoolLib/ThreadPool.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/client.o: client.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR)
