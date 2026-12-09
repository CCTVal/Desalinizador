#include "Wifi_utilities.h"

#if defined(ARDUINO_ARCH_RENESAS)

void Wifi_handler(WiFiClient &client, float temp, float pressure1, float pressure2, float flow)
{
    if (client)
    {
        String currentLine = "";
        String requestLine = ""; // Opcional: para guardar la primera línea HTTP

        while (client.connected())
        {
            if (client.available())
            {
                char c = client.read();

                if (c == '\n')
                {
                    // Si currentLine está vacía, llegamos al final del encabezado HTTP (línea en blanco)
                    if (currentLine.length() == 0)
                    {
                        // 1. EVALUAR COMANDOS ANTES DE RESPONDER
                        if (requestLine.startsWith("GET /pin?state=HIGH"))
                        {
                            digitalWrite(valvePin, HIGH);
                            valve_status = 1;
                            Serial.println("PIN ALTO");
                        }
                        else if (requestLine.startsWith("GET /pin?state=LOW"))
                        {
                            digitalWrite(valvePin, LOW);
                            valve_status = 0;
                            Serial.println("PIN BAJO");
                        }

                        // 2. ENVIAR ENCABEZADOS HTTP
                        client.println("HTTP/1.1 200 OK");
                        client.println("Content-Type: application/json");
                        client.println("Access-Control-Allow-Origin: *");
                        client.print("Valve-status:");
                        client.println(valve_status);
                        client.println("Connection: close");
                        client.println();

                        // 3. RESPONDER CON EL JSON
                        int lecturaA0 = analogRead(A0);
                        float voltaje = lecturaA0 * (5.0 / 1023.0);

                        String json = "{\"sensor_raw\":" + String(lecturaA0) +
                                      ",\"voltaje\":" + String(voltaje, 2) +
                                      ",\"valve-status\":" + String(valve_status) +
                                      ",\"pressure1\":" + String(pressure1) +
                                      ",\"pressure2\":" + String(pressure2) +
                                      ",\"temperature\":" + String(temp) +
                                      ",\"flow\":" + String(flow) +
                                      "}";
                        client.println(json);
                        break;
                    }
                    else
                    {
                        // Si es la primera línea recibida, la guardamos para analizar la URL
                        if (requestLine.length() == 0)
                        {
                            requestLine = currentLine;
                        }

                        // Limpiamos currentLine para leer la siguiente línea del encabezado
                        currentLine = "";
                    }
                }
                else if (c != '\r')
                {
                    currentLine += c;
                }
            }
        }
        client.stop();
    }
}

void Wifi_config_connection(WiFiServer &server, const char *ssid, const char *password, IPAddress &IP, IPAddress &gateway, IPAddress &subnet)
{
    WiFi.disconnect();
    delay(100);
    // Reconfigurar IP y reconectar
    WiFi.config(IP, gateway, subnet);
    WiFi.begin(ssid, password);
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
}

#endif