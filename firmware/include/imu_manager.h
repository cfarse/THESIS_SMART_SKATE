#ifndef IMU_MANAGER_H
#define IMU_MANAGER_H

#include <Arduino.h>
#include "config.h"


namespace IMUManager {
        //initialization of IMU at 200 Hz
        bool init();

        void enableInterrupts();

        void disableInterrupts();

        //reading samples
        bool readSample(IMUSample &sample);

        //ISR
        void handleISR();
        
        bool isDataReady();

        void clearDataReadyFlag();

        void prepareForSleep();        
}


#endif