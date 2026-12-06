#ifndef BLE_MANAGER_H
#define BLE_MANAGER_H


#include "config.h"
#include "circular_buffer.h"
#include <Arduino.h>
#include <ArduinoBLE.h>


namespace BLEManager {
    bool init();

    void poll();    //manages BLE events & connection status

    bool isConnected();

    bool isStreamingRequested();

    bool flushBufferToGATT();

    void startAdvertising();
    
    void stopAdvertising();

    void disconnect();
}

#endif