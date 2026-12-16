#include <unity.h>


#ifndef ARDUINO
#include <Arduino.h>
#include "power_manager.h"
#include "config.h"

void setUp(void) {}
void tearDown(void) {}


void test_power_manager_init(void) {
    TEST_ASSERT_TRUE_MESSAGE(PowerManager::init(), "PowerManager::init() failed to configure battery pins!");
}


void test_battery_voltage_range(void) {
    TEST_ASSERT_TRUE(PowerManager::init());

    float voltage = PowerManager::getBatteryVoltage();

    TEST_ASSERT_GREATER_OR_EQUAL_FLOAT_MESSAGE(3.0f, voltage, "Sampled battery voltage is below physical cutoff threshold (3.0 V)!");
    TEST_ASSERT_LESS_OR_EQUAL_FLOAT_MESSAGE(4.4f, voltage, "Sampled battery voltage exceeds USB charging rail limit (4.4 V)!");
}


void test_battery_percentage_bounds(void) {
    TEST_ASSERT_TRUE(PowerManager::init());

    uint8_t percentage = PowerManager::getBatteryCapacity();

    TEST_ASSERT_GREATER_OR_EQUAL_UINT8(0, percentage);
    TEST_ASSERT_LESS_OR_EQUAL_UINT8(100, percentage);
}


void test_low_battery_threshold_consistency(void) {
    TEST_ASSERT_TRUE(PowerManager::init());

    float voltage = PowerManager::getBatteryVoltage();
    bool is_low = PowerManager::isBatteryCritical();

    if (voltage < BAT_MIN_VOLTAGE) {
        TEST_ASSERT_TRUE_MESSAGE(is_low, "isLowBattery() failed to report TRUE when voltage fell below threshold!");
    } else {
        TEST_ASSERT_FALSE_MESSAGE(is_low, "isLowBattery() incorrectly reported TRUE when voltage was healthy!");
    }
}


void test_battery_enable_gate_switching(void) {
    TEST_ASSERT_TRUE(PowerManager::init());

    float active_voltage = PowerManager::getBatteryVoltage();
    TEST_ASSERT_GREATER_THAN_FLOAT(3.0f, active_voltage);
}


void setup() {
    UNITY_BEGIN();
    RUN_TEST(test_power_manager_init);
    RUN_TEST(test_battery_voltage_range);
    RUN_TEST(test_battery_percentage_bounds);
    RUN_TEST(test_low_battery_threshold_consistency);
    RUN_TEST(test_battery_enable_gate_switching);
    UNITY_END();
}


void loop() {}



#else
void setup() {
    UNITY_BEGIN();
    UNITY_END();
}

void loop() {}
#endif