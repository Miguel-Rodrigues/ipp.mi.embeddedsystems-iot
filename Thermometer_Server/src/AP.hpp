// External Dependencies
#include <WiFi.h>
#include <WebServer.h>
#include "WebPage.h"

// Global Definitions
#define SerialDEBUGSerial
#define UART_BAUD115200
#define BUILTIN_LED2

// Global Variables
extern WiFiServer server;

// Function Prototypes
void ProcessWebPage(void);