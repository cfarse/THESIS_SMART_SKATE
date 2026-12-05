#pragma once


#include "config.h"
#include "imu_manager.h"
#include <Arduino.h>


class CircularBuffer {
    public:
        CircularBuffer();
        bool push(const IMUSample &sample);
        bool pop(IMUSample &sample);
        uint16_t size();
        bool isFull();
        bool isEmpty();
        void clear();

    private:
        IMUSample buffer[FIFO_BUFFER_CAPACITY];
        volatile uint16_t head;
        volatile uint16_t tail;
        volatile uint16_t count;
};