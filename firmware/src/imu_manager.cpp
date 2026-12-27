#include "imu_manager.h"
#include "circular_buffer.h"
#include <LSM6DS3.h>
#include <Wire.h>


#define LSM6DS3_I2C_ADDR_1 0x6A
#define LSM6DS3_I2C_ADDR_2 0x6B

#define WHO_AM_I 0x0F
#define REG_INT1_CTRL 0x0D  //interrupt mapping on INT1
#define REG_CTRL1_XL 0x10   //accelerometer control
#define REG_CTRL2_G 0x11    //gyroscope control
#define REG_CTRL3_C 0x12    //global functions control
#define REG_OUTX_L_G 0x22   //starting REG for sequential reading

// +/-16g range: 0.488 mg/LSB → 0.000488 g/LSB 
// +/-2000 dps range: 70 mdps/LSB → 0.07 dps/LSB 
static constexpr float ACCEL_SENSITIVITY_16G = 0.000488f; 
static constexpr float GYRO_SENSITIVITY_2000DPS = 0.07f;

static volatile bool s_dataReadyFlag = false;
static volatile bool s_interruptEnabled = false;

static void imu_isr_wrapper();

namespace IMUManager {

    
    static uint8_t s_detectedI2cAddr = LSM6DS3_I2C_ADDR_1;

    #ifndef PIN_SDA
    #define PIN_SDA 4
    #endif

    #ifndef PIN_SCL
    #define PIN_SCL 5
    #endif

    static void recoverI2cBus() {
        pinMode(PIN_SDA, INPUT_PULLUP);
        pinMode(PIN_SCL, INPUT_PULLUP);
        delayMicroseconds(10);

        if(digitalRead(PIN_SDA) == LOW) {
            pinMode(PIN_SCL, OUTPUT);
            for (int i = 0; i < 9; i++) {
                digitalWrite(PIN_SCL, LOW);
                delayMicroseconds(10);
                digitalWrite(PIN_SCL, HIGH);
                delayMicroseconds(10);
            }
        }

        pinMode(PIN_SDA, OUTPUT);
        digitalWrite(PIN_SDA, LOW);
        delayMicroseconds(10);
        digitalWrite(PIN_SCL, HIGH);
        delayMicroseconds(10);
        digitalWrite(PIN_SDA, HIGH);
        delayMicroseconds(10);
    }

    bool init() {
        Serial.println("[IMU] entering IMUManager::init()...");
        Serial.flush();

    #ifdef PIN_LSM6DS3TR_C_POWER
        pinMode(PIN_LSM6DS3TR_C_POWER, OUTPUT);
        digitalWrite(PIN_LSM6DS3TR_C_POWER, HIGH);
    #else
        pinMode(32, OUTPUT);
        digitalWrite(32, HIGH);
    #endif
        delay(150);

        recoverI2cBus();

        Wire.end();
        Wire.begin();
        //Wire.setClock(100000);  // 100 kHz (fast I2C)

        #if defined(ARDUINO_ARCH_NRF52) && defined(Wire_h)
        Wire.setWireTimeout(3000 /* us */, true /* reset_on_timeout */);
        #endif

        pinMode(IMU_INTERRUPT_PIN, INPUT);

        Serial.println("[IMU Diagnostic] Scanning I2C bus (0x01 to 0x7F)...");
        Serial.flush();

        uint8_t devicesFound = 0;
        for (uint8_t addr = 1; addr < 127; addr++) {
            Wire.beginTransmission(addr);
            if(Wire.endTransmission() == 0) {
                Serial.print(" → Active device found at I2C address: 0x");
                if (addr < 16) Serial.print("0");
                Serial.println(addr, HEX);
                Serial.flush();
                devicesFound++;
            }
        }

        if (devicesFound == 0) {
            Serial.println("[IMU ERROR] No devices responded on I2C bus. Check power pin connection.");
            Serial.flush();
            return false;
        }

        uint8_t addrsToTry[2] = {LSM6DS3_I2C_ADDR_1, LSM6DS3_I2C_ADDR_2};
        bool sensorFound = false;

        for (uint8_t addr : addrsToTry) {
            Wire.beginTransmission(addr);
            Wire.write(WHO_AM_I);
            if (Wire.endTransmission() == 0) {
                Wire.requestFrom(addr, (uint8_t)1);
                if (Wire.available()) {
                    uint8_t chipId = Wire.read();
                    Serial.print("[IMU debug] Checking I2C: 0x");
                    Serial.print(addr, HEX);
                    Serial.print(" → WHO_AM_I: 0x");
                    Serial.println(chipId, HEX);
                    Serial.flush();

                    if (chipId == 0x6B || chipId == 0x6A) {
                        s_detectedI2cAddr = addr;
                        sensorFound = true;
                        break;
                    }
                }
            }
        }

        if (!sensorFound) {
            Serial.println("[IMU ERROR] No LSM6DS3/LSM6DS3TR-C responding on 0x6A or 0x6B!");
            Serial.flush();
            return false;
        }

        Wire.beginTransmission(s_detectedI2cAddr);
        Wire.write(REG_CTRL3_C);
        Wire.write(0x01);
        Wire.endTransmission();
        delay(20);

        Wire.beginTransmission(s_detectedI2cAddr);
        Wire.write(REG_CTRL1_XL);
        Wire.write(0x54);
        if (Wire.endTransmission() != 0) {
            Serial.println("[IMU ERROR] Failed to write CTRL1_XL");
            return false;
        }

        Wire.beginTransmission(s_detectedI2cAddr);
        Wire.write(REG_CTRL2_G);
        Wire.write(0x5C);
        if (Wire.endTransmission() != 0) {
            Serial.println("[IMU ERROR] Failed to write CTRL2_G");
            return false;
        }

        Wire.beginTransmission(s_detectedI2cAddr);
        Wire.write(REG_CTRL3_C);
        Wire.write(0x04);
        if (Wire.endTransmission() != 0) {
            Serial.println("[IMU ERROR] Failed to write CTRL3_C");
            return false;
        }

        Wire.beginTransmission(s_detectedI2cAddr);
        Wire.write(REG_INT1_CTRL);
        Wire.write(0x01);
        if (Wire.endTransmission() != 0) {
            Serial.println("[IMU ERROR] Failed to write INT1_CTRL");
            return false;
        }

        Serial.print("[IMU SUCCESS] Sensor ready at I2C address 0x");
        Serial.println(s_detectedI2cAddr, HEX);
        Serial.flush();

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

        Wire.beginTransmission(s_detectedI2cAddr);
        Wire.write(REG_OUTX_L_G);
        if (Wire.endTransmission() != 0) return false;

        if (Wire.requestFrom(s_detectedI2cAddr, 12) != 12) return false;

        uint8_t gx_l = Wire.read(); uint8_t gx_h = Wire.read();
        uint8_t gy_l = Wire.read(); uint8_t gy_h = Wire.read();
        uint8_t gz_l = Wire.read(); uint8_t gz_h = Wire.read();
        uint8_t ax_l = Wire.read(); uint8_t ax_h = Wire.read();
        uint8_t ay_l = Wire.read(); uint8_t ay_h = Wire.read();
        uint8_t az_l = Wire.read(); uint8_t az_h = Wire.read();

        int16_t raw_gx = (int16_t)(gx_l | (gx_h << 8));
        int16_t raw_gy = (int16_t)(gy_l | (gy_h << 8));
        int16_t raw_gz = (int16_t)(gz_l | (gz_h << 8));
        int16_t raw_ax = (int16_t)(ax_l | (ax_h << 8));
        int16_t raw_ay = (int16_t)(ay_l | (ay_h << 8));
        int16_t raw_az = (int16_t)(az_l | (az_h << 8));

        sample.gx = raw_gx * GYRO_SENSITIVITY_2000DPS;
        sample.gy = raw_gy * GYRO_SENSITIVITY_2000DPS;
        sample.gz = raw_gz * GYRO_SENSITIVITY_2000DPS;
        sample.ax = raw_ax * ACCEL_SENSITIVITY_16G;
        sample.ay = raw_ay * ACCEL_SENSITIVITY_16G;
        sample.az = raw_az * ACCEL_SENSITIVITY_16G;

        s_dataReadyFlag = false;

        CircularBuffer::push(sample);

        return true;
    }


    void prepareForSleep() {
        disableInterrupts();
    #ifdef PIN_LSM6DS3TR_C_POWER
        digitalWrite(PIN_LSM6DS3TR_C_POWER, LOW);
    #else
        digitalWrite(34, LOW);
        digitalWrite(40, LOW);
    #endif
    }
}


static void imu_isr_wrapper() {
    IMUManager::handleISR();
}