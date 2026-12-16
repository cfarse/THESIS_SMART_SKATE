#include "imu_manager.h"
#include <LSM6DS3.h>
#include <Wire.h>


#define PIN_IMU_PWR PIN_LSM6DS3TR_C_POWER

static LSM6DS3 imuSensor(I2C_MODE, 0x6A);   //from xiao datasheet

static volatile bool s_dataReadyFlag = false;
static volatile bool s_interruptEnabled = false;

static void imu_isr_wrapper();


namespace IMUManager {
    bool init() {
        pinMode(PIN_IMU_PWR, OUTPUT);
        digitalWrite(PIN_IMU_PWR, HIGH);
        delay(10);

        pinMode(IMU_INTERRUPT_PIN, INPUT);

        if (imuSensor.begin() != 0) {
            return false;
        }

        imuSensor.writeRegister(LSM6DS3_ACC_GYRO_CTRL1_XL, 0x84);   // 200 Hz, +-16g
        imuSensor.writeRegister(LSM6DS3_ACC_GYRO_CTRL2_G, 0x8C);    // 200 Hz, +-2000°/s

        return true;
    }


    void enableInterrupts() {
        if (!s_interruptEnabled) {
            s_dataReadyFlag = false;
            attachInterrupt(digitalPinToInterrupt(IMU_INTERRUPT_PIN), imu_isr_wrapper, RISING);
            s_interruptEnabled = true;
        }
    }


    void disableInterrupts() {
        if (s_interruptEnabled) {
            detachInterrupt(digitalPinToInterrupt(IMU_INTERRUPT_PIN));
            s_dataReadyFlag = false;
            s_interruptEnabled = false;
        }
    }


    void handleISR() {
        s_dataReadyFlag = true;
    }


    bool isDataReady() {
        return s_dataReadyFlag;
    }


    void clearDataReadyFlag() {
        s_dataReadyFlag = false;
    }


    bool readSample(IMUSample &sample) {
        sample.timestamp = millis();

        sample.ax = imuSensor.readFloatAccelX();
        sample.ay = imuSensor.readFloatAccelY();
        sample.az = imuSensor.readFloatAccelZ();

        sample.gx = imuSensor.readFloatGyroX();
        sample.gy = imuSensor.readFloatGyroY();
        sample.gz = imuSensor.readFloatGyroZ();

        return true;
    }


    void prepareForSleep() {
        disableInterrupts();
        digitalWrite(PIN_IMU_PWR, LOW);
    }
}


static void imu_isr_wrapper() {
    IMUManager::handleISR();
}