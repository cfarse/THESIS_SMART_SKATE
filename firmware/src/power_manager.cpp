#include "power_manager.h"


PowerManager::PowerManager();


void PowerManager::init() {
    pinMode(PIN_READ_BAT_EN, OUTPUT);
    digitalWrite(PIN_READ_BAT_EN, HIGH);    //low charging

    analogReadResolution(12);   //12 bit ADC resolution
}


float PowerManager::getBatteryVoltage() {
    digitalWrite(PIN_READ_BAT_EN, LOW);
    delayMicroseconds(20);

    uint32_t rawADC = analogRead(PIN_READ_BAT_ADC);

    digitalWrite(PIN_READ_BAT_EN, HIGH);

    //converting from rawADC to battery voltage
    //ADC ref voltage = 3.6V        12-bit resolution = 4095 steps      MPU's resistor divider ratio = 2.0
    float pinVoltage = (rawADC * 3.6f) / 4095.0f;
    float batteryVoltage = pinVoltage * 2.0f;

    return batteryVoltage;
}


uint8_t PowerManager::getBatteryCapacity() {
    float voltage = getBatteryVoltage();

    if (voltage >= 4.2f) return 100;
    if (voltage <= 3.3f) return 0;

    float percentage = ((voltage - 3.3f) / (4.2f - 3.3f)) * 100.0f;

    return (uint8_t) percentage;
}


bool PowerManager::isBatteryCritical() {
    return getBatteryVoltage() <= BAT_MIN_VOLTAGE;
}


void PowerManager::enterSleepMode() {
    Serial.end();   //turn off MPU's USB and peripherals

    #if defined(NRF52_SERIES) || defined(ARDUINO_ARCH_NRF52)
        NRF_POWER->SYSTEMOFF = 1;
    #endif
}