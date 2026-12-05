#pragma once


#include "config.h"
#include <Arduino.h>


class PowerManager {
    public:
        PowerManager();

        void init();

        float getBatteryVoltage();

        uint8_t getBatteryCapacity();   //0% -- 100%

        bool isBatteryCritical();   //true = battery under 3.3V (unsafe)

        void enterSleepMode();
};