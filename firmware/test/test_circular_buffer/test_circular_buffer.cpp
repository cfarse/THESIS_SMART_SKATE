#include <unity.h>
#include "circular_buffer.h"
#include "config.h"


#ifndef FIFO_BUFFER_CAPACITY
#define FIFO_BUFFER_CAPACITY 128
#endif


void setUp(void) {
    CircularBuffer::clear();
}


void test_circular_buffer_initialization(void) {
    TEST_ASSERT_TRUE(CircularBuffer::init());
    TEST_ASSERT_TRUE(CircularBuffer::isEmpty());
    TEST_ASSERT_FALSE(CircularBuffer::isFull());
    TEST_ASSERT_EQUAL_UINT32(0, CircularBuffer::available());
}


void test_circular_buffer_single_push_pop(void) {
    IMUSample sample_in = {1000, 0.12f, -0.98f, 9.81f, 1.5f};
    IMUSample sample_out;

    TEST_ASSERT_TRUE(CircularBuffer::push(sample_in));
    TEST_ASSERT_EQUAL_UINT32(1, CircularBuffer::available());
    TEST_ASSERT_FALSE(CircularBuffer::isEmpty());

    TEST_ASSERT_TRUE(CircularBuffer::pop(sample_out));
    TEST_ASSERT_EQUAL_UINT32(1000, sample_out.timestamp);
    TEST_ASSERT_EQUAL_FLOAT(9.81f, sample_out.az);
    TEST_ASSERT_TRUE(CircularBuffer::isEmpty());
    TEST_ASSERT_EQUAL_UINT32(0, CircularBuffer::available());
}


void test_circular_buffer_full_capacity_guard(void) {
    IMUSample dummy = {0, 0.0f, 0.0f, 0.0f, 0.0f};

    const size_t max_capacity = FIFO_BUFFER_CAPACITY - 1;

    for (size_t i = 0; i < max_capacity; i++) {
        dummy.timestamp = i;
        TEST_ASSERT_TRUE(CircularBuffer::push(dummy));
    }

    TEST_ASSERT_TRUE(CircularBuffer::isFull());
    TEST_ASSERT_EQUAL_UINT32(max_capacity, CircularBuffer::available());

    TEST_ASSERT_FALSE(CircularBuffer::push(dummy));
}


void test_circular_buffer_threshold_detection(void) {
    IMUSample dummy = {0, 0.0f, 0.0f, 0.0f, 0.0f};

    for (size_t i = 0; i < 10; i++) {
        TEST_ASSERT_TRUE_MESSAGE(CircularBuffer::push(dummy), "Push failed during threshold test!");
    }

    TEST_ASSERT_TRUE(CircularBuffer::isThresholdReached(10));
    TEST_ASSERT_TRUE(CircularBuffer::isThresholdReached(5));
    TEST_ASSERT_FALSE(CircularBuffer::isThresholdReached(11));
}


void test_circular_buffer_pop_batch(void) {
    IMUSample sample_in[5];
    IMUSample sample_out[10];

    for (size_t i = 0; i < 5; i++) {
        sample_in[i].timestamp = 100 + i;
        CircularBuffer::push(sample_in[i]);
    }

    TEST_ASSERT_EQUAL_UINT32(5, CircularBuffer::available());

    size_t popped_count = CircularBuffer::popBatch(sample_out, 10);

    TEST_ASSERT_EQUAL_UINT32(5, popped_count);
    TEST_ASSERT_EQUAL_UINT32(104, sample_out[4].timestamp);
    TEST_ASSERT_TRUE(CircularBuffer::isEmpty());
}


void test_circular_buffer_index_wraparound(void) {
    IMUSample sample_in, sample_out;

    for (size_t i = 0; i < FIFO_BUFFER_CAPACITY * 3; i++) {
        sample_in.timestamp = i;
        TEST_ASSERT_TRUE(CircularBuffer::push(sample_in));
        TEST_ASSERT_TRUE(CircularBuffer::pop(sample_out));
        TEST_ASSERT_EQUAL_UINT32(i, sample_out.timestamp);
    }
    TEST_ASSERT_TRUE(CircularBuffer::isEmpty());
}


#ifdef ARDUINO
#include <Arduino.h>
void setup() {
    delay(2000);
    UNITY_BEGIN();
    RUN_TEST(test_circular_buffer_initialization);
    RUN_TEST(test_circular_buffer_single_push_pop);
    RUN_TEST(test_circular_buffer_full_capacity_guard);
    RUN_TEST(test_circular_buffer_threshold_detection);
    RUN_TEST(test_circular_buffer_pop_batch);
    RUN_TEST(test_circular_buffer_index_wraparound);
    UNITY_END();
}
void loop() {}
#else
int main(int argc, char **argv) {
    UNITY_BEGIN();
    RUN_TEST(test_circular_buffer_initialization);
    RUN_TEST(test_circular_buffer_single_push_pop);
    RUN_TEST(test_circular_buffer_full_capacity_guard);
    RUN_TEST(test_circular_buffer_threshold_detection);
    RUN_TEST(test_circular_buffer_pop_batch);
    RUN_TEST(test_circular_buffer_index_wraparound);
    return UNITY_END();
}
#endif