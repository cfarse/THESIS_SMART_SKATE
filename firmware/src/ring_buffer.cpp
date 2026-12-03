#include "ring_buffer.h"


RingBuffer::RingBuffer() : head(0), tail(0), count(0) {
    //clearing buffer memory at initialization
    memset((void*)buffer, 0, sizeof(buffer));
}


bool RingBuffer::push(const IMUSample &sample) {
    noInterrupts();

    if (count >= FIFO_BUFFER_CAPACITY) {
        interrupts();
        return false;
    }

    buffer[head] = sample;
    head = (head + 1) % FIFO_BUFFER_CAPACITY;
    count++;

    interrupts();
    return true;
}


bool RingBuffer::pop(IMUSample &sample) {
    noInterrupts();

    if (count == 0) {
        interrupts();
        return false;
    }

    sample = buffer[tail];
    tail = (tail + 1) % FIFO_BUFFER_CAPACITY;
    count--;

    interrupts();
    return true;
}


uint16_t RingBuffer::size() {
    noInterrupts();
    uint16_t curr_count = count;
    interrupts();
    return curr_count;
}


bool RingBuffer::isFull() {
    return size() >= FIFO_BUFFER_CAPACITY;
}


bool RingBuffer::isEmpty() {
    return size() == 0;
}


void RingBuffer::clear() {
    noInterrupts(); 
    head = 0;
    tail = 0;
    count = 0;
    interrupts();
}