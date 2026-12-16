#ifndef POWER_MANAGER_H
#define POWER_MANAGER_H


#include "config.h"
#include <Arduino.h>


#define INACTIVITY_TIMEOUT 60000    //60s


namespace PowerManager {
    bool init();

    void resetInactivityTimer();

    bool checkInactivityTimeout();

    float getBatteryVoltage();

    uint8_t getBatteryCapacity();   //0% -- 100%

    void enterSystemOff();

    void handleSystemFault();

    bool isBatteryCritical();
}


#endif