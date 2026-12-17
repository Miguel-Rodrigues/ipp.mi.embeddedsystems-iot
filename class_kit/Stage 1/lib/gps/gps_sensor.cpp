#include "config.hpp"

#if GPS_SIMULATION == 0

#include "gps.hpp"

bool readGPS(GPSData &data) {
    return false;
}

#endif