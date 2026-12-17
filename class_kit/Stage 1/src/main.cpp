#include <Arduino.h>

#include "pins.hpp"
#include "gps.hpp"
#include "network.hpp"
#include "config.hpp"

#pragma region Function_declarations

void initialize();
bool validateGPS(const GPSData &data);
bool detectOutlier(const GPSData &data);
void applyMovingAverage(GPSData &data);

#pragma endregion Function_declarations

// Main code

void setup() {
  initialize();
  setupWiFi();
  setupMQTT();
}

void loop() {
  // put your main code here, to run repeatedly:

  digitalWrite(BUILTIN_LED, 1);

  GPSData gps_data;
  if (!readGPS(gps_data)) {
    Serial.print("Could not get a GPS Read");
    return;
  }

  if (!validateGPS(gps_data)) {
    Serial.print("GPS Data is not valid");
    return;
  }

  if (!detectOutlier(gps_data)) {
    Serial.print("Outlier! The GPS data is erratic.");
    return;
  }

  applyMovingAverage(gps_data);
  publishMQTT(gps_data);

  digitalWrite(LED_BUILTIN, 0);
  delay(SAMPLE_INTERVAL);
}

#pragma region Function_definitions

void initialize() {

}

bool validateGPS(const GPSData &data) {

}

bool detectOutlier(const GPSData &data) {

}

void applyMovingAverage(GPSData &data) {

}

#pragma endregion Function_definitions