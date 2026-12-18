#include "circular_buffer.h"
#include <atomic>


static_assert((FIFO_BUFFER_CAPACITY & (FIFO_BUFFER_CAPACITY - 1)) == 0,
                "Compilation error: FIFO_BUFFER_CAPACITY must be a power of 2!!!");


static IMUSample s_buffer[FIFO_BUFFER_CAPACITY];

static std::atomic<size_t> s_head{0};
static std::atomic<size_t> s_tail{0};

static const size_t BUFFER_MASK = FIFO_BUFFER_CAPACITY - 1;


namespace CircularBuffer {
    bool init() {
        clear();
        return true;
    }


    bool push(const IMUSample &sample) {
        size_t currentHead = s_head.load(std::memory_order_relaxed);
        size_t nextHead = (currentHead + 1) & BUFFER_MASK;

        if (nextHead == s_tail.load(std::memory_order_acquire)) {
            return false;
        }

        s_buffer[currentHead] = sample;
        s_head.store(nextHead, std::memory_order_release);

        return true;
    }


    bool pop(IMUSample &sample) {
        size_t currentTail = s_tail.load(std::memory_order_relaxed);
        size_t currentHead = s_head.load(std::memory_order_acquire);

        if (currentHead == currentTail) return false;        

        sample = s_buffer[currentTail];
        size_t nextTail = (currentTail + 1) & BUFFER_MASK;

        s_tail.store(nextTail, std::memory_order_release);
        
        return true;
    }


    size_t popBatch(IMUSample* dest, size_t maxSamples) {
        size_t count = 0;
        while(count < maxSamples && pop(dest[count])) count++;

        return count;
    }


    size_t available() {
        size_t head = s_head.load(std::memory_order_acquire);
        size_t tail = s_tail.load(std::memory_order_acquire);

        return (head - tail) & BUFFER_MASK;
    }


    bool isThresholdReached(size_t threshold) {
        return available() >= threshold;
    }


    bool isFull() {
        size_t head = s_head.load(std::memory_order_relaxed);
        size_t tail = s_tail.load(std::memory_order_acquire);
        return ((head + 1) & BUFFER_MASK) == tail;
    }


    bool isEmpty() {
        return s_head.load(std::memory_order_acquire) == s_tail.load(std::memory_order_relaxed);
    }


    void clear() {
        s_head.store(0, std::memory_order_seq_cst);
        s_tail.store(0, std::memory_order_seq_cst);
    }
}