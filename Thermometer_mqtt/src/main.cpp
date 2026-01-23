#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "CircularBuffer.hpp"

#define ADC_5_VREF_mV 5000.0 // in millivolt
#define ADC_33_VREF_mV 3300.0 // in millivolt
#define ADC_RESOLUTION 4096.0 // ESP32 ADC resolution
#define PIN_LM35 36 // ESP32 pin GIOP36 (ADC1_0) connected to LM35
#define PIN_HIH4030 39 // ESP32 pin GIOP37 (ADC1_3) connected to HIH-4030

#define SerialDEBUG Serial
#define UART_BAUD 115200
#define BUILTIN_LED 2

#define MQTT_AUTH true
#define MQTT_USERNAME "admin"
#define MQTT_PASSWORD "admin12345"

// WiFi Credentials
const char* WIFI_SSID = "Miguel's Hotspot"; // Enter SSID here
const char* WIFI_PASSWORD = "superGorilla"; //Enter Password here

// MQTT Settings
const char* MQTT_SERVER = "10.172.215.130";
const String MQTT_HOSTNAME = "ESP32_IoT_Portalegre_MCRodrigues";
const char* MQTT_TOPIC_LOG = "IoT/log";
const char* MQTT_TOPIC_DAT = "IoT/External/EnvironmentInfo";

const char* JSON_TEMPLATE_1_HOSTNAME = "{\"hostname\":\"";
const char* JSON_TEMPLATE_2_SAMPLE = "\",\"sample\":";
const char* JSON_TEMPLATE_3_TEMP = ",\"temperature\":";
const char* JSON_TEMPLATE_4_TERM = "}";

// Global Variables
WiFiClient wifi_client;
PubSubClient mqtt_client(MQTT_SERVER, 1883, wifi_client);
CircularBuffer tmp_buffer;
CircularBuffer hum_buffer;
unsigned long sample;

// Webpage timeout management
unsigned long currentTime = millis();// Current time
unsigned long previousTime = 0;// Previous time
const long timeoutTime = 2000;// Define timeout time in milliseconds

void initialize() {
  pinMode(BUILTIN_LED, OUTPUT);
  Serial.begin(UART_BAUD);
  delay(500);
  
  Serial.println("ESP32 Initilializing...");
}

void acquireSample() {
    int tmpVal = analogRead(PIN_LM35);  // read the ADC value from the temperature sensor
    int humVal = analogRead(PIN_HIH4030); // read the ADC value from the humidity sensor
    enqueue(&tmp_buffer, tmpVal);
    enqueue(&hum_buffer, humVal);
    sample++;
}

void blink(int times, int wait){
  for (int i = 0; i < times; i++){
    digitalWrite(BUILTIN_LED, i&0x01);
    delay(wait);
  }
}

void connectWifi() {
  char i;
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to '");
  Serial.print(WIFI_SSID);
  Serial.print("'...");
  
  while(WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    digitalWrite(BUILTIN_LED, i=!i);
  }

  Serial.print("OK\n    Connected to ");
  Serial.println(WIFI_SSID);
  blink(6, 100);
}

void connectMqtt(){
  char i;
  Serial.print("Connecting to MQTT Broker...");
  while(!mqtt_client.connect(MQTT_HOSTNAME.c_str(), MQTT_USERNAME, MQTT_PASSWORD)) {
    delay(500);
    Serial.print(".");
    digitalWrite(BUILTIN_LED, i=!i);
  }
  Serial.print("OK\n    Connected to  MQTT Broker ");
  Serial.println(MQTT_SERVER);
  mqtt_client.publish(MQTT_TOPIC_LOG, String("CONNECTED " + MQTT_HOSTNAME).c_str());
  blink(6, 100);
}

// Temperature Sample initialization
void prebuffer(){
  char i;
  Serial.print("Prebuffering...");
  for(int i = 0; i < BUFFER_SIZE; i++) {
    acquireSample();
    Serial.print(".");
    digitalWrite(BUILTIN_LED, i&0x01);
    delay(50);
  }
  sample = 0;

  Serial.println("Done");
}

void setup() {
  initialize();
  connectWifi();
  connectMqtt();
  prebuffer();

  // Service Initialization
  Serial.print(" == ");
  Serial.print(MQTT_HOSTNAME);
  Serial.println(" ==");
  Serial.println("Sensor service started");
}

void loop() {
  digitalWrite(BUILTIN_LED, HIGH); // Light LED on as busy
  acquireSample();
  
  // convert ADC value to voltage to the temperature in °C
  float tmpValue = getMeanValue(&tmp_buffer) * (ADC_5_VREF_mV / ADC_RESOLUTION);
  float tempC = tmpValue / 10;
  String tempC_str(tempC, 2);
  
  // convert ADC value to voltage to relative Humidity in %
  float humValue = getMeanValue(&hum_buffer) * (ADC_33_VREF_mV / ADC_RESOLUTION);
  float relHum = humValue / 10;
  String relHum_str(relHum, 2);

  Serial.print("Sample: #"); // print the temperature in the Serial Monitor:
  Serial.print(sample); // print the temperature in °C
  Serial.print(" Temperature: "); // print the temperature in the Serial Monitor:
  Serial.print(tempC_str); // print the temperature in °C
  Serial.print(" Humidity: "); // print the temperature in the Serial Monitor:
  Serial.print(tempC_str); // print the temperature in °C
  Serial.println("°C");

  mqtt_client.publish(MQTT_TOPIC_DAT, String(
    JSON_TEMPLATE_1_HOSTNAME + MQTT_HOSTNAME +
    JSON_TEMPLATE_2_SAMPLE + sample +
    JSON_TEMPLATE_3_TEMP + tempC +
    JSON_TEMPLATE_4_TERM).c_str());

  digitalWrite(BUILTIN_LED, LOW); // Light LED off as idle
  delay(5000);
}