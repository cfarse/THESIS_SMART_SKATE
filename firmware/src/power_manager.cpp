#include "power_manager.h"
#include <nrf.h>
#include <nrf_gpio.h>


static uint32_t s_lastActivityTime = 0;


namespace PowerManager {
    bool init() {
        pinMode(PIN_RED_LED, OUTPUT);
        digitalWrite(PIN_RED_LED, HIGH);    //red LED off

        pinMode(PIN_READ_BAT_EN, OUTPUT);
        digitalWrite(PIN_READ_BAT_EN, HIGH);    //low charging

        resetInactivityTimer();

        return true;
    }


    void resetInactivityTimer() {
        s_lastActivityTime = millis();
    }


    bool checkInactivityTimeout() {
        return (millis() - s_lastActivityTime) >= INACTIVITY_TIMEOUT;
    }


    float getBatteryVoltage() {
        digitalWrite(PIN_READ_BAT_EN, LOW);
        delay(1);   //for stabilizing analog circuit

        analogReadResolution(12);   //12-bit ADC value

        uint32_t rawADC = analogRead(PIN_READ_BAT_ADC);

        digitalWrite(PIN_READ_BAT_EN, HIGH);

        //converting from rawADC to battery voltage
        //ADC ref voltage = 3.6V        12-bit resolution = 4095 steps      MPU's resistor divider ratio = 2.0
        float pinVoltage = (rawADC * 3.6f) / 4095.0f;
        float batteryVoltage = pinVoltage * 2.0f;

        return batteryVoltage;
    }


    uint8_t getBatteryCapacity() {
        float voltage = getBatteryVoltage();

        if (voltage >= 4.2f) return 100;
        if (voltage <= 3.3f) return 0;

        float percentage = ((voltage - 3.3f) / (4.2f - 3.3f)) * 100.0f;

        return (uint8_t) constrain(percentage, 0.0f, 100.0f);
    }


    void enterSystemOff() {
        digitalWrite(PIN_RED_LED, HIGH);

        uint32_t nrfGpioPin = g_ADigitalPinMap[IMU_INTERRUPT_PIN];

        nrf_gpio_cfg_sense_input(
            nrfGpioPin,
            NRF_GPIO_PIN_PULLDOWN,
            NRF_GPIO_PIN_SENSE_HIGH
        );

        __DSB();
        NRF_POWER->SYSTEMOFF = 1;

        while(1) {
            __WFE();
        }
    }


    void handleSystemFault() {
        while(1) {
            digitalWrite(PIN_RED_LED, LOW);
            delay(100);
            digitalWrite(PIN_RED_LED, HIGH);
            delay(100);
        }
    }


    bool isBatteryCritical() {
        return getBatteryVoltage() <= BAT_MIN_VOLTAGE;
    }
}