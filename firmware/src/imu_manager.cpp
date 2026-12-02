#include "imu_manager.h"
#include <LSM6DS3.h>


static LSM6DS3 myIMU(I2C_MODE, 0x6A);   //from xiao datasheet

volatile bool IMUManager::dataReady = false;

IMUManager::IMUManager() {}

void IMUManager::handleInterrupt() {
    dataReady = true;
}

bool IMUManager::init() {
    if (myIMU.init() != 0) {
        return false;
    }

    if (!configureSensor()) {
        return false
    }

    pinMode(IMU_INTERRUPT_PIN, INPUT_PULLDOWN);
    attachInterrupt(digitalPinToInterrupt(IMU_INTERRUPT_PIN), IMUManager::handleInterrupt, RISING);

    return true;
}

bool IMUManager::configureSensor() {
    myIMU.settings.accelSampleRate = 208;
    myIMU.settings.accelRange = IMU_ACCEL_RANGE;

    myIMU.settings.accelLowPassFilterBW = 0;
    myIMU.settings.accelBandWidth = 100;    //Nyquist freq: suppresses high-frequency deck vibration before sampling

    myIMU.settings.gyroSampleRate = 208;
    myIMU.settings.gyroRange = IMU_GYRO_RANGE;

    return true;
}

bool IMUManager::readSample() {
    sample.timestamp = millis();

    sample.ax = myIMU.readFloatAccelX();
    sample.ay = myIMU.readFloatAccelY();
    sample.az = myIMU.readFloatAccelZ();

    sample.gx = myIMU.readFloatGyroX();
    sample.gy = myIMU.readFloatGyroY();
    sample.gz = myIMU.readFloatGyroZ();

    dataReady = false;
    return true;
}