#include <Arduino.h>

#define SerialDEBUG Serial
#define UART_BAUD 115200
#define BUILTIN_LED 2

void setup() {
  // Sets the serial channels (DEBUG and GSM modem communications)
  SerialDEBUG.begin(UART_BAUD);
  delay(100);

  // Model Information
  SerialDEBUG.println();
  SerialDEBUG.println("==================================================");
  SerialDEBUG.println("*************** ESP32-S3-DevKitC-1 ***************");
  SerialDEBUG.println("************ ESP32-S3-WROOM-2-N16R8V *************");
  SerialDEBUG.println("==================================================");
  SerialDEBUG.printf("ESP32 Model %s with %dx cores at %dMHz\n",ESP.getChipModel(),ESP.getChipCores(),ESP.getCpuFreqMHz());
  SerialDEBUG.println("Firmware v0.0");
  SerialDEBUG.println("==================================================");
  SerialDEBUG.println();
 
  // Memory Information
  SerialDEBUG.println("==================================================");
  SerialDEBUG.printf("Flash Memory: %d, at %d MHz\n",ESP.getFlashChipSize(),ESP.getFlashChipSpeed()/1000000);
  SerialDEBUG.println("==================================================");
  SerialDEBUG.printf("Internal RAM size : %u \n", ESP.getHeapSize());
  SerialDEBUG.printf("Internal RAM free : %u \n", ESP.getFreeHeap());
  SerialDEBUG.printf("Internal RAM maximum allocable size : %u \n", ESP.getMaxAllocHeap());
  SerialDEBUG.println("==================================================");

  // Built-in LED TEST
  pinMode(BUILTIN_LED, OUTPUT);
  SerialDEBUG.print("\nUser LED blinking (5x) ...");
  for (char i=0; i<10; i++){
    digitalWrite(BUILTIN_LED, i&0x01);
    delay(500);
    SerialDEBUG.print(".");
  }
  digitalWrite(BUILTIN_LED, HIGH); // LED off
  SerialDEBUG.println(" OK");
}

void loop() {
  // put your main code here, to run repeatedly:
}