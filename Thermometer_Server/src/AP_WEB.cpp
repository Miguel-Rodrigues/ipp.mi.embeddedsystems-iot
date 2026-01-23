#include "AP.h"

// Global Variables
WiFiServer server(80);

// Processes the HTML Request
void ProcessWebPage(void){

    // Webpage timeout management
    unsigned long currentTime = millis();// Current time
    static unsigned long previousTime = 0;// Previous time
    const long timeoutTime = 2000;// Define timeout time in milliseconds
    static String header;// Variable to store the HTTP request

    WiFiClient client = server.available();// Listen for incoming clients
    if (client) {// If a new client connects,
        currentTime = millis();
        previousTime = currentTime;
        Serial.println("New Client.");// print a message out in the serial port

        