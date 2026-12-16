#include <unity.h>

#ifdef ARDUINO
#include <Arduino.h>
#include <Wire.h>
#include "imu_manager.h"
#include "config.h"


#define LSM6DS3_I2C_ADDR 0x6A
#define WHO_AM_I_REG 0x0F
#define EXPECTED_CHIP_ID 0x69


void setUp(void) {
    IMUManager::clearDataReadyFlag();
}


void tearDown(void) {
    IMUManager::disableInterrupts();
}


void test_imu_power_and_chip_id(void) {
    pinMode(PIN_LSM6DS3TR_C_POWER, OUTPUT);
    digitalWrite(PIN_LSM6DS3TR_C_POWER, HIGH);
    delay(10);

    Wire.begin();
    Wire.beginTransmission(LSM6DS3_I2C_ADDR);
    Wire.write(WHO_AM_I_REG);
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, Wire.endTransmission(), "I2C transmission to address 0x6A failed!");

    Wire.requestFrom((uint8_t)LSM6DS3_I2C_ADDR, (uint8_t)1);
    TEST_ASSERT_TRUE_MESSAGE(Wire.available() > 0, "No bytes returned from WHO_AM_I register!");

    uint8_t chip_id = Wire.read();
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(EXPECTED_CHIP_ID, chip_id, "LSM6DS3TR-C WHO_AM_I register chip ID mismatch!");
}


void test_imu_manager_init(void) {
    TEST_ASSERT_TRUE_MESSAGE(IMUManager::init(), "IMUManager::init() failed to initialize sensor!");
}


void test_imu_hardware_interrupt(void) {
    TEST_ASSERT_TRUE(IMUManager::init());

    IMUManager::enableInterrupts();
    TEST_ASSERT_FALSE(IMUManager::isDataReady());

    unsigned long start_time = millis();
    while(!IMUManager::isDataReady() && (millis() - start_time < 50)) {
        delay(1);
    }

    TEST_ASSERT_TRUE_MESSAGE(IMUManager::isDataReady(), "IMU hardware interrupt failed to trigger s_dataReadyFlag!");

    IMUManager::clearDataReadyFlag();
    TEST_ASSERT_FALSE(IMUManager::isDataReady());

    IMUManager::disableInterrupts();
}


void test_imu_manager_read_sample(void) {
    TEST_ASSERT_TRUE(IMUManager::init());
    IMUSample sample;
    TEST_ASSERT_TRUE(IMUManager::readSample(sample));
}


void test_imu_manager_prepare_for_sleep(void) {
    IMUManager::prepareForSleep();
    TEST_ASSERT_FALSE(IMUManager::isDataReady());
}


void setup() {
    delay(2000);

    UNITY_BEGIN();
    RUN_TEST(test_imu_power_and_chip_id);
    RUN_TEST(test_imu_manager_init);
    RUN_TEST(test_imu_hardware_interrupt);
    RUN_TEST(test_imu_manager_read_sample);
    RUN_TEST(test_imu_manager_prepare_for_sleep);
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