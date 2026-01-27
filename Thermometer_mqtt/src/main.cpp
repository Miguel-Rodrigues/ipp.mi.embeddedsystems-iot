#include <Arduino.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WiFi.h>

#include "CircularBuffer.hpp"

#define ADC_33_VREF_mV 3300.0 // in millivolts
#define ADC_RESOLUTION 4095.0 // 12 bits
#define PIN_LM35 36           // ESP32 pin GPIO36 (ADC1_0) connected to LM35
#define PIN_HIH4030 39        // ESP32 pin GPIO39 (ADC1_3) connected to HIH-4030
#define BUILTIN_LED 2         // ESP32 pin GPIO39 connected to built-in LED
#define PIN_EXTERNAL_LED 32   // ESP32 pin GPIO32 connected to external LED
#define PIN_POTENTIOMETER 34  // ESP32 pin GPIO34 connected to Potentiometer
#define SerialDEBUG Serial
#define UART_BAUD 115200

#define MQTT_AUTH true
#define MQTT_USERNAME "admin"
#define MQTT_PASSWORD "admin12345"

using namespace std;

// WiFi Credentials
const char *WIFI_SSID = "IoT_WiFi_Test"; // Enter SSID here
const char *WIFI_PASSWORD = "12345678"; // Enter Password here

// MQTT Settings
const char *MQTT_SERVER = "172.28.109.136"; // Had to use IP from inspect because I have no DNS on my hotspot
const String MQTT_HOSTNAME = "ESP32_IoT_Portalegre_MCRodrigues";
const char *MQTT_TOPIC_LOG = "IoT/log";
const char *MQTT_TOPIC_ENV = "IoT/External/EnvironmentInfo";
const char *MQTT_TOPIC_LED = "IoT/Lab/LightControl";
const char *MQTT_TOPIC_POT = "IoT/Lab/Potentiometer";

// Global Variables
WiFiClient wifi_client;
PubSubClient mqtt_client(MQTT_SERVER, 1883, wifi_client);
StaticJsonDocument<200> outputJson;
StaticJsonDocument<200> potJson;
char outputChar[200];
CircularBuffer tmp_buffer;
CircularBuffer hum_buffer;
uint32_t sample;
uint16_t potValue;

// Webpage timeout management
unsigned long currentTime = millis(); // Current time
unsigned long previousTime = 0;       // Previous time
const long timeoutTime = 2000;        // Define timeout time in milliseconds

void mqttReceiver(String topic, byte *payload, unsigned int length)
{
  Serial.print(" Message arrived [");
  Serial.print(topic);
  Serial.print("] ");

  StaticJsonDocument<200> jsonDoc;
  DeserializationError err = deserializeJson(jsonDoc, payload, length);
  if (err) {
    Serial.println(err.c_str());
    return;
  }
  
  if (topic == MQTT_TOPIC_LED && jsonDoc["set_lights"].is<bool>()) {
    bool lights = jsonDoc["set_lights"].as<bool>();
    digitalWrite(PIN_EXTERNAL_LED, lights ? HIGH : LOW);
  }

  Serial.println();
}

void initialize()
{
  pinMode(BUILTIN_LED, OUTPUT);
  pinMode(PIN_EXTERNAL_LED, OUTPUT);
  analogSetWidth(10); //10 bits, 12 have too much noise...
  analogSetPinAttenuation(PIN_LM35, ADC_11db);
  analogSetPinAttenuation(PIN_HIH4030, ADC_11db);

  Serial.begin(UART_BAUD);
  delay(500);

  Serial.println("ESP32 Initializing...");

  outputJson["temperature_unit"] = "C";
  outputJson["humidity_unit"] = "%";
  outputJson["hostname"] = MQTT_HOSTNAME;
  
  potJson["hostname"] = MQTT_HOSTNAME;
  potJson["potentiometer_unit"] = "%";
}

void acquireSample()
{
  int tmpVal = analogReadMilliVolts(PIN_LM35);    // read the ADC value from the temperature sensor
  int humVal = analogReadMilliVolts(PIN_HIH4030); // read the ADC value from the humidity sensor
  potValue = analogRead(PIN_POTENTIOMETER);     // read the ADC value from the potentiometer sensor
  enqueue(&tmp_buffer, tmpVal);
  enqueue(&hum_buffer, humVal);
  sample = (sample + 1) % UINT32_MAX;
}

void blink(int times, int wait)
{
  for (int i = 0; i < times; i++)
  {
    digitalWrite(BUILTIN_LED, i & 0x01);
    delay(wait);
  }
}

void connectWifi()
{
  char i;
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to '");
  Serial.print(WIFI_SSID);
  Serial.print("'...");

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
    digitalWrite(BUILTIN_LED, i = !i);
  }

  Serial.print("OK\n    Connected to ");
  Serial.println(WIFI_SSID);
  blink(6, 100);
}

void connectMqtt()
{
  char i;
  Serial.print("Connecting to MQTT Broker...");
  while (!mqtt_client.connect(MQTT_HOSTNAME.c_str(), MQTT_USERNAME, MQTT_PASSWORD))
  {
    delay(500);
    Serial.print("."); 
    digitalWrite(BUILTIN_LED, i = !i);
  }

  Serial.print("OK\n    Connected to  MQTT Broker ");
  Serial.println(MQTT_SERVER);
  mqtt_client.publish(MQTT_TOPIC_LOG, String("CONNECTED " + MQTT_HOSTNAME).c_str());
  mqtt_client.setCallback(mqttReceiver);
  mqtt_client.subscribe(MQTT_TOPIC_LED);
  blink(6, 100);
}

// Temperature Sample initialization
void prebuffer()
{
  char i;
  Serial.print("Prebuffering...");
  for (int i = 0; i < BUFFER_SIZE; i++)
  {
    acquireSample();
    Serial.print(".");
    digitalWrite(BUILTIN_LED, i & 0x01);
    delay(50);
  }
  sample = 0;

  Serial.println("Done");
}

void setup()
{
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

void loop()
{
  mqtt_client.loop();
  digitalWrite(BUILTIN_LED, HIGH); // Light LED on as busy
  acquireSample();

  // convert ADC temperature probe voltage to the temperature in °C
  float tmpValue = getMeanValue(&tmp_buffer);
  float tempC = (tmpValue / 10);
  String tempC_str(tempC, 2);

  // convert ADC humidity sensor voltage to relative Humidity in %
  float humValue = getMeanValue(&hum_buffer);
  float relHum = (humValue / ADC_33_VREF_mV - 0.16) / 0.0062;
  if (relHum > 100.0) relHum = 100.0;
  if (relHum < 0.0)   relHum = 0.0;
  String relHum_str(relHum, 2);

  // convert ADC potentiometer value to percentage
  float potRatio = (potValue / ADC_RESOLUTION) * 100;
  Serial.println(potValue);
  String potRatio_str(potRatio, 2);
  
  
  Serial.print("Sample: #");
  Serial.print(sample);           // print the sample number
  Serial.print("; Temperature: ");
  Serial.print(tempC_str);        // print the temperature in °C
  Serial.print("C°; Humidity: ");
  Serial.print(relHum_str);       // print the humidity in %
  Serial.print("%; Potentiometer: ");
  Serial.print(potRatio_str);     // print the potetiometer ratio in %
  Serial.println("%");

  outputJson["sample"] = sample;
  outputJson["temperature"] = tempC;
  outputJson["humidity"] = relHum_str;

  potJson["potentiometer"] = potRatio_str;

  serializeJson(outputJson, outputChar);
  mqtt_client.publish(MQTT_TOPIC_ENV, outputChar);

  serializeJson(potJson, outputChar);
  mqtt_client.publish(MQTT_TOPIC_POT, outputChar);

  digitalWrite(BUILTIN_LED, LOW); // Light LED off as idle
  delay(5000);
}