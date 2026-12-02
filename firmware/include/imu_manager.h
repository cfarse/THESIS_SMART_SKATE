#pragma once


#include <Arduino.h>
#include "config.h"


struct IMUSample {
    uint32_t timestamp; //in milliseconds
    float ax, ay, az;
    float gx, gy, gz;
};


class IMUManager {
    public:
        IMUManager();

        //initialization of IMU at 200 Hz
        bool init();

        //reading samples
        bool readSample(IMUSample &sample);

        //ISR
        static volatile bool dataReady;
        static void handleInterrupt();

    private:
        bool configureSensor();
};