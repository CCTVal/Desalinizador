#include <Arduino.h>

#if defined(ARDUINO_ARCH_RENESAS)
#include <WiFiS3.h>
#include "Wifi_utilities.h"
#endif

#include <SPI.h>
#include "I2CScanner.h"
#include <Adafruit_MAX31865.h>
#include "HX711.h"

// The value of the Rref resistor. Use 430.0 for PT100 and 4300.0 for PT1000
#define RREF 430.0
// The 'nominal' 0-degrees-C resistance of the sensor
// 100.0 for PT100, 1000.0 for PT1000
#define RNOMINAL 100.0

// Macro para habilitar funcionalidades inalámbricas
// #define WIFI

// PINs config

// const int CS_PIN_RTD = 10; // Chip select pin for MAX31865
const int interruptPin_pulsecounter = 2;
const int analogPin_presure1 = A0;
const int analogPin_presure2 = A1;
const int valvePin = 4;

// HX711 circuit wiring
const int LOADCELL_DOUT_PIN = 13;
const int LOADCELL_SCK_PIN = 12;
HX711 scale;
float scale_correction = 1.0;

// handlers
unsigned long last_millis_sensors = 0;
unsigned long last_millis_print = 0;
unsigned long actual_millis = 0;
volatile unsigned long int pulse_counter = 0;
unsigned long int last_pulses = 0;
unsigned long int diff_pulses = 0;

// Sensor values
int presure1 = 0;
int presure2 = 0;
float I_presure1_out = 0.0;
float I_presure2_out = 0.0;
float Vref = 5.0;    // Reference voltage for the ADC on Arduino
float R_med = 210.0; // Resistance of the shunt resistor in oh
float P1_bar = 0.0;
float P2_bar = 0.0;
int valve_status = 0; // 0 = closed, 1 = open
float temp_water = 0.0;

int pressure1_window[4] = {0, 0, 0, 0}; // Array to hold the last 4 pressure readings
int pressure2_window[4] = {0, 0, 0, 0}; // Array to hold the last 4 pressure readings

// Function definitions
// void PrintRTDStatus(uint8_t status);
void IR_pulse_counter();

// Use software SPI: CS, DI, DO, CLK
// Adafruit_MAX31865 thermo = Adafruit_MAX31865(10, 11, 12, 13);
// use hardware SPI, just pass in the CS pin
Adafruit_MAX31865 thermo = Adafruit_MAX31865(10);

#if defined(ARDUINO_ARCH_RENESAS)
#if defined(WIFI)
// Reemplaza con los datos del Hotspot de tu notebook
String current_ssid = "DESAL-WIFI";
String current_password = "cctval1234";

IPAddress local_IP(192, 168, 137, 50);
IPAddress gateway(192, 168, 137, 1); // IP del notebook
IPAddress subnet(255, 255, 255, 0);

WiFiServer server(80);
#endif
#endif

void procesarComandosSeriales();
float generarFloatAleatorio(float minVal, float maxVal);

void setup()
{
    Serial.begin(115200);
    while (!Serial)
        ;
    Serial.println(F("Boot"));

    thermo.begin(MAX31865_3WIRE); // set to 2WIRE or 4WIRE as necessary
    Serial.println(F("MAX31865 Configured"));
    // give the sensor time to set up
    delay(100);

    // Configure interruptions for pulse counter
    pinMode(interruptPin_pulsecounter, INPUT);
    pinMode(valvePin, OUTPUT);
    attachInterrupt(digitalPinToInterrupt(interruptPin_pulsecounter), IR_pulse_counter, RISING);

    // Configure HX711 chip
    scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);

#if defined(ARDUINO_ARCH_RENESAS)
#if defined(WIFI)
    Serial.println("----------conectando a wifi----------");
    Serial.print("Conectando a ");
    Serial.println(current_ssid);
    Serial.print("Configuración IP, gateway y subnet:");
    WiFi.config(local_IP, gateway, subnet);
    Serial.println("OK");

    WiFi.begin(current_ssid.c_str(), current_password.c_str());
    int intentos = 0;
    while (WiFi.status() != WL_CONNECTED && intentos < 20)
    {
        delay(500);
        Serial.print(".");
        intentos++;
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println("\n¡Conectado!");
        Serial.print("IP Arduino: ");
        Serial.println(WiFi.localIP());
        server.begin();
    }
    else
    {
        Serial.println("\nError al conectar.");
    }
#endif
#endif
}

void loop()
{
    procesarComandosSeriales();
#if defined(ARDUINO_ARCH_RENESAS)
#if defined(WIFI)
    WiFiClient client = server.available();
    // P1_bar = generarFloatAleatorio(7.0, 8.0);
    // P2_bar = generarFloatAleatorio(6.9, 7.5);
    // temp_water = generarFloatAleatorio(20.1, 23.6);
    Wifi_handler(client, temp_water, P1_bar, P2_bar, diff_pulses);
#endif
#endif

    actual_millis = millis();
    if (actual_millis - last_millis_sensors > 200) // measure sensors every 200ms
                                                   // la idea es tener 4 mediciones por sensor para mostrar el promedio móvil
                                                   // se podría cambiar la lógica de medición haciendo que la app consulte al arduino cada X segundos, y el arduino esté constantemente sensando a su rítmo.
    {
        last_millis_sensors = actual_millis;

        // Desplazamos las mediciones anteriores a la izquierda
        pressure1_window[0] = pressure1_window[1];
        pressure1_window[1] = pressure1_window[2];
        pressure1_window[2] = pressure1_window[3];

        // Guardamos la nueva lectura analógica en la última posición
        pressure1_window[3] = analogRead(analogPin_presure1);

        // Desplazamos las mediciones anteriores a la izquierda
        pressure2_window[0] = pressure2_window[1];
        pressure2_window[1] = pressure2_window[2];
        pressure2_window[2] = pressure2_window[3];

        // Guardamos la nueva lectura analógica en la última posición
        pressure2_window[3] = analogRead(analogPin_presure2);
    }
    if (actual_millis - last_millis_print > 1000) // Serial print every second with usefull information of sensors
    {
        last_millis_print = actual_millis; // update last_millis_print
        noInterrupts();                    // disable interrupts while reading shared variables
        diff_pulses = pulse_counter;
        pulse_counter = 0;
        interrupts();
        // --- PROMEDIO MÓVIL ---
        // Sumamos los 4 valores guardados en la ventana
        long suma_pressure1 = 0;
        long suma_pressure2 = 0;
        for (int i = 0; i < 4; i++)
        {
            suma_pressure1 += pressure1_window[i];
            suma_pressure2 += pressure2_window[i];
        }
        // Calculamos la media de las lecturas ADC (presure1 promedio)
        float presure1_avg = suma_pressure1 / 4.0;
        float presure2_avg = suma_pressure2 / 4.0;

        // Opcional: Para evitar divisiones por cero o imprecisiones de 1023
        I_presure1_out = (Vref * presure1_avg) / (1023.0 * R_med) * 1000.0; // mA usando el promedio
        I_presure2_out = (Vref * presure2_avg) / (1023.0 * R_med) * 1000.0;

        P1_bar = I_presure1_out * 6.25 - 25; // Bar calculado desde el promedio
        P2_bar = I_presure2_out * 6.25 - 25;
        temp_water = thermo.temperature(RNOMINAL, RREF);

        String mensaje = String(diff_pulses) + " , " +
                         String(presure1_avg) + " , " +
                         String(I_presure1_out) + " , " +
                         String(P1_bar) + " , " +
                         String(presure2_avg) + " , " +
                         String(I_presure2_out) + " , " +
                         String(P2_bar) + " , " +
                         String(temp_water) + " , " +
                         String(valve_status) + " , ";
        Serial.println(mensaje);

        // PRUEBA DE PESA
        if (scale.is_ready())
        {
            long reading = scale.read_average(5);
            Serial.print("HX711 reading: ");
            Serial.println(reading);
        }
        else
        {
            Serial.println("HX711 not found.");
        }
    }
}

#if defined(ARDUINO_ARCH_RENESAS)
#if defined(WIFI)
void reconectarWiFi()
{
    Serial.println("\nReconectando a la red Wi-Fi...");
    WiFi.disconnect();
    delay(100);

    WiFi.config(local_IP, gateway, subnet);
    WiFi.begin(current_ssid.c_str(), current_password.c_str());

    int intentos = 0;
    while (WiFi.status() != WL_CONNECTED && intentos < 20)
    {
        delay(500);
        Serial.print(".");
        intentos++;
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        server.begin();
        Serial.println("\nConexión exitosa!");
        Serial.print("SSID actual: ");
        Serial.println(current_ssid);
        Serial.print("Servidor activo en: http://");
        Serial.println(WiFi.localIP());
    }
    else
    {
        Serial.println("\nError al conectar. Verifica las credenciales.");
    }
}
#endif
#endif

void procesarComandosSeriales()
{
    if (Serial.available() > 0)
    {
        String comando = Serial.readStringUntil('\n');
        comando.toLowerCase();
        comando.trim(); // Elimina espacios extra, \r y \n

        if (comando == "open")
        {
            digitalWrite(valvePin, HIGH);
            valve_status = 1;
            Serial.println("[OK] Pin LEVANTADO (HIGH)");
        }
        else if (comando == "close")
        {
            digitalWrite(valvePin, LOW);
            valve_status = 0;
            Serial.println("[OK] Pin BAJADO (LOW)");
        }
        else if (comando == "tare")
        {
            scale.tare(5);
            Serial.println("[OK] Tared");
        }
        else if (comando.startsWith("scale"))
        {
            int index_equal = comando.indexOf('=');
            if (index_equal != -1)
            {
                String scale_str = comando.substring(index_equal + 1);
                scale_correction = scale_str.toFloat();
                if (scale_str.length() == 0 || isnan(scale_correction) || isinf(scale_correction) || scale_correction <= 0.0f)
                {
                    Serial.println("[ERR] Invalid scale correction format. Try: SCALE=123.45. This factor is ...");
                }
                else
                {
                    scale.set_scale(scale_correction);
                    Serial.print("[OK] Scale factor updated to: ");
                    Serial.println(scale.get_scale(), 2);
                }
            }
        }
#if defined(ARDUINO_ARCH_RENESAS)
#if defined(WIFI)
        else if (comando.startsWith("SSID ") || comando.startsWith("ssid "))
        {
            String nuevoSSID = comando.substring(5);
            nuevoSSID.trim();

            if (nuevoSSID.length() > 0)
            {
                current_ssid = nuevoSSID;
                Serial.print("Nuevo SSID guardado: ");
                Serial.println(current_ssid);

                reconectarWiFi();
            }
            else
            {
                Serial.println("Error: El SSID no puede estar vacío.");
            }
        }
        else if (comando.startsWith("PASS ") || comando.startsWith("pass "))
        {
            String nuevaPass = comando.substring(5);
            nuevaPass.trim();

            if (nuevaPass.length() >= 8)
            { // WPA2 requiere mínimo 8 caracteres
                current_password = nuevaPass;
                Serial.print("Nueva contraseña guardada: ");
                Serial.println(current_password);

                reconectarWiFi();
            }
            else
            {
                Serial.println("Error: La contraseña debe tener al menos 8 caracteres.");
            }
        }
#endif
#endif
    }
}

void IR_pulse_counter()
{
    pulse_counter++;
}

float generarFloatAleatorio(float minVal, float maxVal)
{
    // Genera un número entero aleatorio grande para tener alta resolución decimal (ej. entre 0 y 10000)
    long randomInt = random(0, 10001);

    // Mapea ese entero al rango [minVal, maxVal]
    float randomFloat = minVal + (float)randomInt / 10000.0 * (maxVal - minVal);

    return randomFloat;
}