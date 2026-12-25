CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -g -fsanitize=address -O2
INCLUDES := -I. -I../storage -I../execution -I../btree -I../buffer_pool
LIBS     := -luring -pthread

BPM_SRCS := ../buffer_pool/async_disk_manager.cpp \
            ../buffer_pool/buffer_pool_manager.cpp \
            ../buffer_pool/disk_manager.cpp \
            ../buffer_pool/io_uring_manager.cpp \
            ../buffer_pool/lru_k_replacer.cpp

STORAGE_SRCS := ../storage/table_heap.cpp

HDRS     := $(wildcard *.h) $(wildcard ../storage/*.h) $(wildcard ../execution/*.h) $(wildcard ../buffer_pool/*.h)
SRCS     := concurrency_test.cpp $(STORAGE_SRCS) $(BPM_SRCS)
TARGET   := concurrency_test

.PHONY: all clean test test1 test2 test3 test4 test5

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

test5: $(TARGET)
	./$(TARGET) 5

clean:
	rm -f $(TARGET) *.db
