#pragma once


#include "config.h"
#include "circular_buffer.h"
#include <Arduino.h>
#include <ArduinoBLE.h>


class BLEManager {
    public:
        BLEManager();

        bool init();

        void poll();    //manages BLE events & connection status

        bool isConnected();

        bool streamIMUData(CircularBuffer &CircularBuffer); //pops samples from buffer and sends notification

        bool readCommand(uint8_t &commandByte); //checks for incoming commands from host
    
    private:
        BLEService imuService;
        BLECharacteristic imuDataChar;
        BLEByteCharacteristic commandChar;

        bool connectedState;
};