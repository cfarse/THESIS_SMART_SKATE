#include "BLE_manager.h"


static BLEService imuService(BLE_SERVICE_UUID);

static BLECharacteristic dataCharacteristic(
    BLE_CHAR_IMU_DATA_UUID,
    BLERead | BLENotify,
    BLE_MAX_PAYLOAD_SIZE,
    true    //= fixed length byte buffer
);

// 0x00 = stop, 0x01 = start
static BLEByteCharacteristic controlCharacteristic(
    BLE_CHAR_COMMAND_UUID,
    BLERead | BLEWrite
);

static bool s_isStreaming = false;
static uint8_t s_packetBuffer[BLE_MAX_PAYLOAD_SIZE];


namespace BLEManager {
    bool init() {
        if (!BLE.begin()) {
            return false;
        }
        
        //BLE.setMTU(196)

        BLE.setLocalName(DEVICE_NAME);
        BLE.setDeviceName(DEVICE_NAME);
        BLE.setAdvertisedService(imuService);

        imuService.addCharacteristic(dataCharacteristic);
        imuService.addCharacteristic(controlCharacteristic);

        BLE.addService(imuService);

        controlCharacteristic.writeValue((uint8_t)0x00);
        BLE.advertise();

        return true;
    }


    void poll() {
        BLE.poll();

        if (!isConnected()) {
            s_isStreaming = false;
            return;
        }

        if (controlCharacteristic.written()) {
            uint8_t cmd = controlCharacteristic.value();
            if (cmd == 0x01) {
                s_isStreaming = true;
            } else if (cmd == 0x00) {
                s_isStreaming = false;
            }
        }
    }


    bool isConnected() {
        BLEDevice central = BLE.central();
        return central && central.connected();
    }


    bool isStreamingRequested() {
        return isConnected() && s_isStreaming;
    }


    bool flushBufferToGATT() {
        if (!isStreamingRequested()) {
            return false;
        }

        if (!CircularBuffer::isThresholdReached(BLE_SAMPLES_PER_PACKET)) {
            return false;
        }

        IMUSample samples[BLE_SAMPLES_PER_PACKET];
        size_t poppedCount = CircularBuffer::popBatch(samples, BLE_SAMPLES_PER_PACKET);

        if (poppedCount == 0) {
            return false;
        }

        size_t bytesToCopy = poppedCount * sizeof(IMUSample);
        memcpy(s_packetBuffer, samples, bytesToCopy);   //pack raw samples structs into binary payload buffer

        bool success = dataCharacteristic.writeValue(s_packetBuffer, bytesToCopy);

        return success; 
    }


    void startAdvertising() {
        if (!BLE.advertising()) {
            BLE.advertise();
        }
    }


    void stopAdvertising() {
        if (BLE.advertising()) {
            BLE.stopAdvertise();
        }
    }


    void disconnect() {
        BLEDevice central = BLE.central();
        if (central && central.connected()) {
            central.disconnect();
        }
        s_isStreaming = false;
    }
}