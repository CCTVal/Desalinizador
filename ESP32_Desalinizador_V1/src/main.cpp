#include <Arduino.h>

#include "HX711.h"
#include <Adafruit_MAX31865.h>

// HX711 circuit wiring
const int LOADCELL_DOUT_PIN = 33;
const int LOADCELL_SCK_PIN = 32;

// Use software SPI: CS, DI (DATA INPUT MAX31865 / MOSI ESP32), DO (DATA OUTPUT MAX31865 / MISO ESP32), CLK
Adafruit_MAX31865 thermo = Adafruit_MAX31865(5, 18, 19, 23);
// The value of the Rref resistor. Use 430.0 for PT100 and 4300.0 for PT1000
#define RREF 430.0
// The 'nominal' 0-degrees-C resistance of the sensor
// 100.0 for PT100, 1000.0 for PT1000
#define RNOMINAL 100.0

HX711 scale;

void setup()
{
    Serial.begin(115200);
    scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
    thermo.begin(MAX31865_2WIRE); // set to 2WIRE or 4WIRE as necessary
}

void loop()
{

    if (scale.wait_ready_timeout(1000))
    {
        long reading = scale.read();
        Serial.print("HX711 reading: ");
        Serial.println(reading);
    }
    else
    {
        Serial.println("HX711 not found.");
    }

    delay(1500);

    uint16_t rtd = thermo.readRTD();

    Serial.print("RTD value: ");
    Serial.println(rtd);
    float ratio = rtd;
    ratio /= 32768;
    Serial.print("Ratio = ");
    Serial.println(ratio, 8);
    Serial.print("Resistance = ");
    Serial.println(RREF * ratio, 8);
    Serial.print("Temperature = ");
    Serial.println(thermo.temperature(RNOMINAL, RREF));

    // Check and print any faults
    uint8_t fault = thermo.readFault();
    if (fault)
    {
        Serial.print("Fault 0x");
        Serial.println(fault, HEX);
        if (fault & MAX31865_FAULT_HIGHTHRESH)
        {
            Serial.println("RTD High Threshold");
        }
        if (fault & MAX31865_FAULT_LOWTHRESH)
        {
            Serial.println("RTD Low Threshold");
        }
        if (fault & MAX31865_FAULT_REFINLOW)
        {
            Serial.println("REFIN- > 0.85 x Bias");
        }
        if (fault & MAX31865_FAULT_REFINHIGH)
        {
            Serial.println("REFIN- < 0.85 x Bias - FORCE- open");
        }
        if (fault & MAX31865_FAULT_RTDINLOW)
        {
            Serial.println("RTDIN- < 0.85 x Bias - FORCE- open");
        }
        if (fault & MAX31865_FAULT_OVUV)
        {
            Serial.println("Under/Over voltage");
        }
        thermo.clearFault();
    }
    Serial.println();
    delay(1000);
}