#define GPS_SIMULATION 1

#include <unity.h>
#include "config.hpp"
#include "platform.hpp"

void setUp(void) {
    setDefaultSettings();
    delay(1000); 
}

void tearDown(void) {
    // nothing to do here...
}

int main( int argc, char **argv) {
    UNITY_BEGIN();

    // RUN_TEST(...);

    return UNITY_END();
}