#ifndef _CONFIG_H_
#define _CONFIG_H_

// Defined at compile time
// Value 1: use simulated GPS data without the physical module.
// Value 0: acquire GPS coordinates over UART.
#ifndef GPS_SIMULATION
#define GPS_SIMULATION 1
#endif

#include <cstdint>

// Using fixed-size buffers to make memory usage predictable and avoid heap
// fragmentation, at the cost of reserving space for the worst case.
struct Settings {
  uint32_t magic;
  char device_id[32];
  char admin_password[32];

  char mqtt_server[64];
  uint16_t mqtt_port;
  char mqtt_user[32];
  char mqtt_password[32];
  char mqtt_topic[64];

  char wifi_ssid[32];
  char wifi_password[32];
  uint16_t publicationInterval;
  uint16_t sampleInterval;

  char line[32];
  char headsign[32];
};

extern Settings cfg;

void initializeSettings();
void setDefaultSettings();
void saveSettings();
void loadSettings();
void factoryReset();

#endif //_CONFIG_H_