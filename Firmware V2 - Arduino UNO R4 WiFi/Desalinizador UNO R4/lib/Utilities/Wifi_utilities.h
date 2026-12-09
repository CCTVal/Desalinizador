#if defined(ARDUINO_ARCH_RENESAS)

#include <WiFiS3.h>
extern const int valvePin;
extern int valve_status;

void Wifi_handler(WiFiClient &client, float temp, float pressure1, float pressure2, float flow);
void Wifi_config_connection(WiFiServer &server, const char *ssid, const char *password, IPAddress &IP, IPAddress &gateway, IPAddress &subnet);

#endif