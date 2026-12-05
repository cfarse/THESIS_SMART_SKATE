#include "circular_buffer.h"


CircularBuffer::CircularBuffer() : head(0), tail(0), count(0) {
    //clearing buffer memory at initialization
    memset((void*)buffer, 0, sizeof(buffer));
}


bool CircularBuffer::push(const IMUSample &sample) {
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


bool CircularBuffer::pop(IMUSample &sample) {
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


uint16_t CircularBuffer::size() {
    noInterrupts();
    uint16_t curr_count = count;
    interrupts();
    return curr_count;
}


bool CircularBuffer::isFull() {
    return size() >= FIFO_BUFFER_CAPACITY;
}


bool CircularBuffer::isEmpty() {
    return size() == 0;
}


void CircularBuffer::clear() {
    noInterrupts(); 
    head = 0;
    tail = 0;
    count = 0;
    interrupts();
}