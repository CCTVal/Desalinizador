#include <Arduino.h>

#include "HX711.h"
#include <Adafruit_MAX31865.h>

// HX711 circuit wiring
const int LOADCELL_1_DT = 33;
const int LOADCELL_1_SCK = 32;
const int LOADCELL_2_DT = 26;
const int LOADCELL_2_SCK = 25;

HX711 scale1;
HX711 scale2;

// Use software SPI: CS, DI (DATA INPUT MAX31865 / MOSI ESP32), DO (DATA OUTPUT MAX31865 / MISO ESP32), CLK
Adafruit_MAX31865 thermo1 = Adafruit_MAX31865(15, 18, 19, 23);
Adafruit_MAX31865 thermo2 = Adafruit_MAX31865(2, 18, 19, 23);
Adafruit_MAX31865 thermo3 = Adafruit_MAX31865(4, 18, 19, 23);
Adafruit_MAX31865 thermo4 = Adafruit_MAX31865(5, 18, 19, 23);
Adafruit_MAX31865 thermo5 = Adafruit_MAX31865(14, 18, 19, 23);
Adafruit_MAX31865 thermo6 = Adafruit_MAX31865(27, 18, 19, 23);
// The value of the Rref resistor. Use 430.0 for PT100 and 4300.0 for PT1000
#define RREF 430.0
// The 'nominal' 0-degrees-C resistance of the sensor
// 100.0 for PT100, 1000.0 for PT1000
#define RNOMINAL 100.0

void setup()
{
    Serial.begin(115200);
    scale1.begin(LOADCELL_1_DT, LOADCELL_1_SCK);
    scale2.begin(LOADCELL_2_DT, LOADCELL_2_SCK);
    thermo1.begin(MAX31865_2WIRE);
    thermo2.begin(MAX31865_2WIRE);
    thermo3.begin(MAX31865_2WIRE);
    thermo4.begin(MAX31865_2WIRE);
    thermo5.begin(MAX31865_2WIRE);
    thermo6.begin(MAX31865_2WIRE);
}

void loop()
{
    if (scale1.wait_ready_timeout(1000))
    {
        long reading = scale1.read();
        Serial.print("HX711 reading: ");
        Serial.println(reading);
    }
    else
    {
        Serial.println("HX711 not found.");
    }
    delay(2000);

    uint16_t rtd1 = thermo1.readRTD();
    Serial.println("----- TEMP 1 -----");
    Serial.print("RTD 1 value: ");
    Serial.println(rtd1);
    Serial.print("Temperature 1 = ");
    Serial.println(thermo1.temperature(RNOMINAL, RREF));
    Serial.println();
    delay(200);

    uint16_t rtd2 = thermo2.readRTD();
    Serial.println("----- TEMP 2 -----");
    Serial.print("RTD 2 value: ");
    Serial.println(rtd2);
    Serial.print("Temperature 2 = ");
    Serial.println(thermo2.temperature(RNOMINAL, RREF));
    Serial.println();
    delay(200);

    uint16_t rtd3 = thermo3.readRTD();
    Serial.println("----- TEMP 3 -----");
    Serial.print("RTD 3 value: ");
    Serial.println(rtd3);
    Serial.print("Temperature 3 = ");
    Serial.println(thermo3.temperature(RNOMINAL, RREF));
    Serial.println();
    delay(200);

    uint16_t rtd4 = thermo4.readRTD();
    Serial.println("----- TEMP 4 -----");
    Serial.print("RTD 4 value: ");
    Serial.println(rtd4);
    Serial.print("Temperature 4 = ");
    Serial.println(thermo4.temperature(RNOMINAL, RREF));
    Serial.println();
    delay(200);

    uint16_t rtd5 = thermo5.readRTD();
    Serial.println("----- TEMP 5 -----");
    Serial.print("RTD 5 value: ");
    Serial.println(rtd5);
    Serial.print("Temperature 5 = ");
    Serial.println(thermo5.temperature(RNOMINAL, RREF));
    Serial.println();
    delay(200);

    uint16_t rtd6 = thermo6.readRTD();
    Serial.println("----- TEMP 6 -----");
    Serial.print("RTD 6 value: ");
    Serial.println(rtd6);
    Serial.print("Temperature 6 = ");
    Serial.println(thermo6.temperature(RNOMINAL, RREF));
    Serial.println();
    delay(200);
}