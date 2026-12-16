#ifndef CIRCULAR_BUFFER_H
#define CIRCULAR_BUFFER_H


#include "config.h"
#include <atomic>
#include <cstdint>
#include <cstddef>


namespace CircularBuffer {
    bool init();

    bool push(const IMUSample &sample);

    bool pop(IMUSample &sample);

    size_t popBatch(IMUSample* dest, size_t maxSamples);

    size_t available();

    bool isThresholdReached(size_t threshold);

    bool isFull();

    bool isEmpty();

    void clear();
}

#endif