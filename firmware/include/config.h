#ifndef CONFIG_H
#define CONFIG_H


#ifdef ARDUINO 
    #include <Arduino.h>
    
    //hardware interrupt pin
    constexpr uint8_t IMU_INTERRUPT_PIN = P0_11;

    //battery monitoring (from xiao datasheet)
    constexpr uint8_t PIN_READ_BAT_EN = P0_14;
    constexpr uint8_t PIN_READ_BAT_ADC = P0_31;

    constexpr uint8_t PIN_RED_LED = LED_RED;
#else
    #include <cstdint>
    #include <cstddef>

    constexpr uint8_t IMU_INTERRUPT_PIN = 11;
    constexpr uint8_t PIN_READ_BAT_EN = 14;
    constexpr uint8_t PIN_READ_BAT_ADC = 31;

    constexpr uint8_t PIN_RED_LED = 1;
#endif


#define DEVICE_NAME "SmartSkate_IMU"    //to recognize the hardware during Bluetooth connection
#define FIRMWARE_VERSION "1.3.0"
#define SERIAL_BAUD_RATE 115200


constexpr uint16_t IMU_SAMPLE_RATE = 200;   //matching DWN's paper
constexpr uint16_t IMU_SAMPLE_PERIOD = 1000000 / IMU_SAMPLE_RATE;   //5ms

struct IMUSample {
    uint32_t timestamp;
    float ax, ay, az;
    float gx, gy, gz;
};


//IMU parameters (from xiao datasheet)
#define IMU_ACCEL_RANGE 16  // +-16G
#define IMU_GYRO_RANGE 2000 // +-2000°/s


//feature extraction parameters ("IMU-based Trick Classification in Skateboarding" paper)
constexpr float WINDOW_DURATION = 1.0f; // 1s
constexpr float WINDOW_OVERLAP_PERCENTAGE = 5.0f;   // 50%
constexpr uint16_t SAMPLE_PER_WINDOW = (uint16_t)(IMU_SAMPLE_RATE * WINDOW_DURATION);   // 200 samples


#ifndef FIFO_BUFFER_CAPACITY
#define FIFO_BUFFER_CAPACITY 128    //IMU samples every 5ms
#endif                              //BLE transmits every 15-30ms
                                    //margin of 2 sec per trick


//BLE parameters (hopefully)
#define BLE_SERVICE_UUID "19B10000-E8F2-537E-4F6C-D104768A1214"
#define BLE_CHAR_IMU_DATA_UUID "19B10001-E8F2-537E-4F6C-D104768A1214"   //notify (without requiring host polling)
#define BLE_CHAR_COMMAND_UUID "19B10002-E8F2-537E-4F6C-D104768A1214"    //write (to receive directives from host)

constexpr uint8_t BLE_SAMPLES_PER_PACKET = 5;
constexpr uint8_t BLE_MAX_PAYLOAD_SIZE = BLE_SAMPLES_PER_PACKET * sizeof(IMUSample);   //MTU max size = 247 bytes


//battery monitoring
#ifndef BAT_MIN_VOLTAGE
#define BAT_MIN_VOLTAGE 3.3f
#endif


#endif