#ifndef _GPS_H_
#define _GPS_H_

#include <string>
using namespace std;

struct GPSData {
    string device_id;
    string mode;
    float latitude;
    float longitude;
    int timestamp;
};

void initializeSensor();

bool readGPS(GPSData &data);

#endif //_GPS_H_