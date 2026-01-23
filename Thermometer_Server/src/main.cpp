#include <Arduino.h>
#include "CircularBuffer.hpp"
#include <WiFi.h>
#include <WebServer.h>
#include "WebPage.hpp"

#define ADC_VREF_mV 3300.0 // in millivolt
#define ADC_RESOLUTION 4096.0 // ESP32 ADC resolution
#define PIN_LM35 36 // ESP32 pin GIOP36 (ADC1_0) connected to LM35

#define SerialDEBUG Serial
#define UART_BAUD 115200
#define BUILTIN_LED 2

/* WiFi Credentials */
const char* ssid = "ESP32_Miguel";// Enter SSID here
const char* password = "12345678"; //Enter Password here

/* Put IP Address details */
IPAddress local_ip(192,168,1,1);
IPAddress gateway(192,168,1,1);
IPAddress subnet(255,255,255,0);

// Global Variables
WiFiServer server(80);
String header;// Variable to store the HTTP request

// Webpage timeout management
unsigned long currentTime = millis();// Current time
unsigned long previousTime = 0;// Previous time
const long timeoutTime = 2000;// Define timeout time in milliseconds

CircularBuffer buffer;
unsigned long sample;

void acquireSample() {
    int adcVal = analogRead(PIN_LM35); // read the ADC value from the temperature sensor
    enqueue(&buffer, adcVal);
    sample++;
}

void setup() {
  Serial.begin(UART_BAUD);

  // Software AP Initialization
  WiFi.softAP(ssid, password);
  WiFi.softAPConfig(local_ip, gateway, subnet);
  delay(100);

  SerialDEBUG.printf("\n\nSoftware AP with SSID: \"%s\" available on %s\n", ssid,
  local_ip.toString());
  
  // Temperature Sample initialization
  for(int i = 0; i < BUFFER_SIZE; i++) {
    acquireSample();
  }
  sample = 0;

  // Web server Initialization
  server.begin();
  SerialDEBUG.println("HTTP server started");
}

void loop() {
  acquireSample();
  // convert the ADC value to voltage in millivolt
  float milliVolt = getMeanValue(&buffer) * (ADC_VREF_mV / ADC_RESOLUTION);

  // convert the voltage to the temperature in °C
  float tempC = milliVolt / 10;

  Serial.print(" Sample: #"); // print the temperature in the Serial Monitor:
  Serial.print(sample); // print the temperature in °C
  Serial.print(" Temperature: "); // print the temperature in the Serial Monitor:
  Serial.print(tempC); // print the temperature in °C
  Serial.print("°C    \r");
  
  delay(1000);
}