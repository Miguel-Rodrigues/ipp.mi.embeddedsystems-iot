#ifndef _NETWORK_H_
#define _NETWORK_H_

#include "gps.hpp"

void setupWiFi();
void setupMQTT();
void publishMQTT(const GPSData &data);

#endif //_NETWORK_H_