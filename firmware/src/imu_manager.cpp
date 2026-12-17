#include "imu_manager.h"
#include <LSM6DS3.h>
#include <Wire.h>


#define PIN_IMU_PWR PIN_LSM6DS3TR_C_POWER

#define LSM6DS3_I2C_ADDR 0x6A
#define WHO_AM_I 0x0F
#define REG_CTRL3_C 0x12
#define REG_OUTX_L_G 0x22

// +/-16g range: 0.488 mg/LSB → 0.000488 g/LSB 
// +/-2000 dps range: 70 mdps/LSB → 0.07 dps/LSB 
static constexpr float ACCEL_SENSITIVITY_16G = 0.000488f; 
static constexpr float GYRO_SENSITIVITY_2000DPS = 0.07f;

static volatile bool s_dataReadyFlag = false;
static volatile bool s_interruptEnabled = false;

static void imu_isr_wrapper();


namespace IMUManager {
    bool init() {
        pinMode(PIN_IMU_PWR, OUTPUT);
        digitalWrite(PIN_IMU_PWR, HIGH);
        delay(50);

        pinMode(IMU_INTERRUPT_PIN, INPUT);

        Wire.begin();

        Wire.beginTransmission(LSM6DS3_I2C_ADDR);
        Wire.write(WHO_AM_I);
        if (Wire.endTransmission() != 0) return false;

        Wire.requestFrom(LSM6DS3_I2C_ADDR, 1);
        if (!Wire.available() || Wire.read() != 0x69) return false;

        Wire.beginTransmission(LSM6DS3_I2C_ADDR);
        Wire.write(LSM6DS3_ACC_GYRO_CTRL1_XL);
        Wire.write(0x54);
        Wire.endTransmission();

        Wire.beginTransmission(LSM6DS3_I2C_ADDR);
        Wire.write(LSM6DS3_ACC_GYRO_CTRL2_G);
        Wire.write(0x5C);
        Wire.endTransmission();

        Wire.beginTransmission(LSM6DS3_I2C_ADDR);
        Wire.write(REG_CTRL3_C);
        Wire.write(0x04);
        Wire.endTransmission();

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

        Wire.beginTransmission(LSM6DS3_I2C_ADDR);
        Wire.write(REG_OUTX_L_G);
        if (Wire.endTransmission() != 0) return false;

        if (Wire.requestFrom(LSM6DS3_I2C_ADDR, 12) != 12) return false;

        int16_t raw_gx = (int16_t)(Wire.read() | (Wire.read() << 8));
        int16_t raw_gy = (int16_t)(Wire.read() | (Wire.read() << 8));
        int16_t raw_gz = (int16_t)(Wire.read() | (Wire.read() << 8));
        int16_t raw_ax = (int16_t)(Wire.read() | (Wire.read() << 8));
        int16_t raw_ay = (int16_t)(Wire.read() | (Wire.read() << 8));
        int16_t raw_az = (int16_t)(Wire.read() | (Wire.read() << 8));

        sample.gx = raw_gx * GYRO_SENSITIVITY_2000DPS;
        sample.gy = raw_gy * GYRO_SENSITIVITY_2000DPS;
        sample.gz = raw_gz * GYRO_SENSITIVITY_2000DPS;
        sample.ax = raw_ax * ACCEL_SENSITIVITY_16G;
        sample.ay = raw_ay * ACCEL_SENSITIVITY_16G;
        sample.az = raw_az * ACCEL_SENSITIVITY_16G;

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