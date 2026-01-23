#include <Arduino.h>
#include "CircularBuffer.hpp"

#define ADC_VREF_mV 3300.0 // in millivolt
#define ADC_RESOLUTION 4096.0 // ESP32 ADC resolution
#define PIN_LM35 36 // ESP32 pin GIOP36 (ADC1_0) connected to LM35

CircularBuffer buffer;
unsigned long sample;
void acquireSample() {
    int adcVal = analogRead(PIN_LM35); // read the ADC value from the temperature sensor
    enqueue(&buffer, adcVal);
    sample++;
}

void setup() {
  Serial.begin(9600);
  delay(50);
  Serial.println("\r                                                                \rLM35 Testing Program");

  for(int i = 0; i < BUFFER_SIZE; i++) {
    acquireSample();
  }
  
  sample = 0;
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