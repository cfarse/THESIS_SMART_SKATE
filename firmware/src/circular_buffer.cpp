#include "circular_buffer.h"


static IMUSample s_buffer[FIFO_BUFFER_CAPACITY];

static volatile size_t s_head = 0;
static volatile size_t s_tail = 0;

static const size_t BUFFER_MASK = FIFO_BUFFER_CAPACITY - 1;


namespace CircularBuffer {
    bool init() {
        clear();
        return true;
    }


    bool push(const IMUSample &sample) {
        size_t currentHead = s_head;
        size_t nextHead = (currentHead + 1) & BUFFER_MASK;

        if (nextHead == s_tail) {
            return false;
        }

        s_buffer[currentHead] = sample;
        s_head = nextHead;

        return true;
    }


    bool pop(IMUSample &sample) {
        if (isEmpty()) {
            return false;
        }

        size_t currentTail = s_tail;

        sample = s_buffer[currentTail];
        tail = (currentTail + 1) & BUFFER_MASK;
        
        return true;
    }


    size_t popBatch(IMUSample* dest, size_t maxSamples) {
        size_t count = 0;
        while(count < maxSamples && !isEmpty()) {
            pop(dest[count]);
            count++;
        }

        return count;
    }


    size_t available() {
        size_t head = s_head;
        size_t tail = s_tail;

        if (head >= tail) {
            return head - tail;        
        }

        return FIFO_BUFFER_CAPACITY - (tail - head);
    }


    bool isThresholdReached(size_t threshold) {
        return available() >= threshold;
    }


    bool isFull() {
        return ((s_head + 1) & BUFFER_MASK) == s_tail;
    }


    bool isEmpty() {
        return s_head == s_tail;
    }


    void clear() {
        s_head = 0;
        s_tail = 0;
    }
}