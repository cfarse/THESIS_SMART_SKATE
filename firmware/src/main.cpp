#ifndef UNIT_TEST

#include <Arduino.h>
#include "imu_manager.h"
#include "circular_buffer.h"
#include "BLE_manager.h"
#include "power_manager.h"


enum class State {
    INIT,
    IDLE,
    RECORDING,
    STREAMING,
    LOW_POWER,
    ERROR_STATE
};

static State currentState = State::INIT;


void setup() {
    Serial.begin(115200);

    bool success = PowerManager::init() && BLEManager::init() && CircularBuffer::init() && IMUManager::init();

    currentState = success ? State::IDLE : State::ERROR_STATE;
}

void loop() {
    BLEManager::poll();

    switch(currentState) {
        case State::IDLE :
            if (BLEManager::isStreamingRequested()) {
                IMUManager::enableInterrupts();
                PowerManager::resetInactivityTimer();
                currentState = State::RECORDING;
            } else if (PowerManager::checkInactivityTimeout()) {
                currentState = State::LOW_POWER;
            }
            break;
        
        
        case State::RECORDING :
            PowerManager::resetInactivityTimer();

            if (CircularBuffer::isThresholdReached(BLE_SAMPLES_PER_PACKET)) {
                currentState = State::STREAMING;
            } else if (!BLEManager::isConnected()) {
                IMUManager::disableInterrupts();
                currentState = State::IDLE;
            }
            break;


        case State::STREAMING :
            PowerManager::resetInactivityTimer();

            if (BLEManager::flushBufferToGATT()) {
                if (!CircularBuffer::isThresholdReached(BLE_SAMPLES_PER_PACKET)) {
                    currentState = State::RECORDING;
                }
            } else if (!BLEManager::isConnected()) {
                IMUManager::disableInterrupts();
                currentState = State::IDLE;
            }
            break;


        case State::LOW_POWER :
            IMUManager::prepareForSleep();
            BLEManager::stopAdvertising();
            PowerManager::enterSystemOff();
            break;


        case State::ERROR_STATE :
            PowerManager::handleSystemFault();
            break;


        case State::INIT :
            break;
    }
}

#endif