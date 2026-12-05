#include "BLE_manager.h"

BLEManager::BLEManager() :  imuService(BLE_SERVICE_UUID),
                            imuDataChar(BLE_CHAR_IMU_DATA_UUID, BLERead | BLENotify, BLE_MAX_PAYLOAD_SIZE),
                            commandChar(BLE_CHAR_COMMAND_UUID, BLERead | BLEWrite),
                            connectedState(false) {}


bool BLEManager::init() {
    if (!BLE.init()) {
        return false;
    }
    
    BLE.setLocalName(DEVICE_NAME);
    BLE.setAdvertisedService(imuService);

    imuService.addCharacteristic(imuDataChar);
    imuService.addCharacteristic(commandChar);

    BLE.addService(imuService);
    BLE.advertise();

    return true;
}


void BLEManager::poll() {
    BLE.poll();

    //updating flags
    BLEDevice central = BLE.central();
    connectedState = (central && central.connected());
}


bool BLEManager::isConnected() {
    return connectedState;
}


//serializes buffer samples into contigous binary payloads
//and transmits BLE notifications to host
bool BLEManager::streamIMUData(CircularBuffer &CircularBuffer) {
    if (!connectedState) {
        return false;
    }

    const uint16_t sampleSize = sizeof(IMUSample);  //28 bytes per sample
    const uint8_t maxSamplePerPacket = BLE_MAX_PAYLOAD_SIZE / sampleSize;   //240 / 28 = 8 samples

    if (circular_buffer.isEmpty()) {
        return false;
    }

    uint16_t availableSamples = circular_buffer.size();
    uint8_t sampleToPack = (availableSamples >= maxSamplePerPacket) ? maxSamplePerPacket : (uint8_t)availableSamples;

    uint8_t payload[BLE_MAX_PAYLOAD_SIZE];
    uint16_t offset = 0;

    //pop samples from buffer
    for (uint8_t i = 0; i < sampleToPack; i++) {
        IMUSample sample;
        if (circular_buffer.pop(sample)) {
            memcpy(&payload[offset], &sample, sampleSize);
            offset += sampleSize;
        }
    }

    if (offset > 0) {
        return imuDataChar.writeValue(payload, offset);
    }

    return false;
}


bool BLEManager::readCommand(uint8_t &commandByte) {
    if (commandChar.written()) {
        commandByte = commandChar.value();
        return true;
    }

    return false;
}