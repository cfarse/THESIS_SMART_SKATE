#include <Arduino.h>
#include <LSM6DS3.h>
#include <Wire.h>

LSM6DS3 myIMU(I2C_MODE, 0x6A);

#define PIN_CHARGE_SPEED P0_13  //HIGH = low charging (50mA), LOW = high charging (100mA)
#define PIN_READ_BAT_EN P0_14   //enables battery voltage divider
#define PIN_READ_BAT_ADC P0_31  //analog input for battery voltage (WATCH OUT IF THE PIN IS THE CORRECT ONE)

void setup() {
    Serial.begin(115200);

    pinMode(LED_RED, OUTPUT);
    digitalWrite(LED_RED, HIGH);    //red LED turned off

    pinMode(PIN_CHARGE_SPEED, OUTPUT);
    digitalWrite(PIN_CHARGE_SPEED, LOW);    //100mA charging

    pinMode(PIN_READ_BAT_EN, OUTPUT);
    digitalWrite(PIN_READ_BAT_EN, HIGH);    //disabled (saving power)

    if (myIMU.begin() != 0) {
        while (1) {
            digitalWrite(LED_RED, !digitalRead(LED_RED));   //rapid blink for errors
            delay(100);
        }
    }

    digitalWrite(LED_RED, LOW);     //permanent red = hardware initialized
}

void loop() {
    Serial.print("X: ");
    Serial.print(myIMU.readFloatAccelX(), 4);
    Serial.print(" | Y: ");
    Serial.print(myIMU.readFloatAccelY(), 4);
    Serial.print(" | Z: ");
    Serial.print(myIMU.readFloatAccelZ(), 4);

    Serial.println('\n');

    delay(1000);
}
