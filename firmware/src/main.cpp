#ifndef UNIT_TEST

#include <Arduino.h>
#include "imu_manager.h"
#include "circular_buffer.h"
#include "BLE_manager.h"
#include "power_manager.h"


enum class State {
    INIT,
    IDLE,
    RECORDING_AND_STREAMING,
    LOW_POWER,
    ERROR_STATE
};

static State currentState = State::INIT;


void changeState(State newState) {
    if (newState != currentState) {
        currentState = newState;
        Serial.print("STATE CHANGE ----> ");
        switch (currentState) {
            case State::IDLE : Serial.println("IDLE"); break;
            case State::RECORDING_AND_STREAMING : Serial.println("RECORDING AND STREAMING"); break;
            case State::LOW_POWER : Serial.println("LOW POWER"); break;
            case State::ERROR_STATE : Serial.println("ERROR STATE"); break;
            case State::INIT : Serial.println("INIT"); break;
        }
    }
}


void setup() {
    Serial.begin(115200);

    while (!Serial && millis() < 4000);
    Serial.println("\n=========================================="); 
    Serial.println(" SMART SKATE MCU FIRMWARE BOOTING "); 
    Serial.println("==========================================");

    bool p_ok = PowerManager::init();
    Serial.print("1 power manager init:    "); Serial.println(p_ok ? "SUCCEDED" : "FAILED");

    bool b_ok = BLEManager::init();
    Serial.print("2 BLE manager init:    "); Serial.println(b_ok ? "SUCCEDED" : "FAILED");

    bool c_ok = CircularBuffer::init();
    Serial.print("3 circular buffer init:    "); Serial.println(c_ok ? "SUCCEDED" : "FAILED");

    bool i_ok = IMUManager::init();
    Serial.print("4 IMU manager init:    "); Serial.println(i_ok ? "SUCCEDED" : "FAILED");/*
    Serial.flush();

    IMUSample dummySample;
    IMUManager::readSample(dummySample);

    Serial.print("battery voltage: ");
    Serial.flush();
    Serial.println(PowerManager::getBatteryVoltage());
    Serial.print("bettery percentage: ");
    Serial.println(PowerManager::getBatteryCapacity());
    Serial.flush();
*/
    bool success = p_ok && b_ok && c_ok && i_ok;

    if (success) {
        Serial.println("All init function succeded");
        changeState(State::IDLE);
    } else {
        Serial.println("ERROR: one or more init function failed");
        changeState(State::ERROR_STATE);
    }
}

void loop() {
    BLEManager::poll();

    switch(currentState) {
        case State::IDLE :
            if (BLEManager::isStreamingRequested()) {
                CircularBuffer::clear();
                IMUManager::enableInterrupts();
                PowerManager::resetInactivityTimer();
                changeState(State::RECORDING_AND_STREAMING);
            } else if (PowerManager::checkInactivityTimeout()) {
                changeState(State::LOW_POWER);
            } else {
                delay(2);   //for energy saving purposes
            }
            break;
        
        
        case State::RECORDING_AND_STREAMING :
            PowerManager::resetInactivityTimer();

            if (!BLEManager::isConnected() || !BLEManager::isStreamingRequested()) {
                IMUManager::disableInterrupts();
                changeState(State::IDLE);
                break;
            } 

            if (IMUManager::isDataReady()) {
                IMUSample sample;
                IMUManager::readSample(sample);
            }

            if (CircularBuffer::isThresholdReached(BLE_SAMPLES_PER_PACKET)) {
                BLEManager::flushBufferToGATT();
            }
            break;


        case State::LOW_POWER :
            Serial.println("Inactivity timeout, entering system OFF mode");
            IMUManager::prepareForSleep();
            BLEManager::stopAdvertising();
            PowerManager::enterSystemOff();
            break;


        case State::ERROR_STATE :
            Serial.println("ERROR: system in fault condition");
            PowerManager::handleSystemFault();
            break;


        case State::INIT :
            break;
    }
}

#endif