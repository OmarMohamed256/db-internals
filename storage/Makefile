CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -g -fsanitize=address -O0
INCLUDES := -I. -I../buffer_pool -I../btree
LIBS     := -luring -pthread

BPM_SRCS := ../buffer_pool/async_disk_manager.cpp \
            ../buffer_pool/buffer_pool_manager.cpp \
            ../buffer_pool/disk_manager.cpp \
            ../buffer_pool/io_uring_manager.cpp \
            ../buffer_pool/lru_k_replacer.cpp

STORAGE_SRCS := table_heap.cpp

HDRS    := $(wildcard *.h) $(wildcard ../buffer_pool/*.h) $(wildcard ../btree/*.h)
SRCS     := table_test.cpp $(STORAGE_SRCS) $(BPM_SRCS)
TARGET   := table_test

.PHONY: all clean test test1 test2 test3 test4

all: $(TARGET)

$(TARGET): $(SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(SRCS) -o $@ $(LIBS)

test: $(TARGET)
	./$(TARGET)

test1: $(TARGET)
	./$(TARGET) 1

test2: $(TARGET)
	./$(TARGET) 2

test3: $(TARGET)
	./$(TARGET) 3

test4: $(TARGET)
	./$(TARGET) 4

clean:
	rm -f $(TARGET) *.db
