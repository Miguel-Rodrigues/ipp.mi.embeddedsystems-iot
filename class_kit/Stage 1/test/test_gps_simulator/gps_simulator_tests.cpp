#define GPS_SIMULATION 1

#include <unity.h>
#include "config.hpp"
#include "gps.hpp"
#include "gps_debug.hpp"
#include "Platform.hpp"

#ifndef TEST_CASE
#define TEST_CASE(...)
#endif


// ---- Scenario (repeats every CYCLE_LEN samples) ----
//  0-24  moving
// 25-34  stationary (stop at a tram stop), jitter only
// 35-44  moving
// 45-47  invalid samples (no fix, tram keeps moving)
// 48-59  moving
//    60  unrealistic jump (flagged valid by the "receiver")
// 61-69  moving

void setUp(void) {
    initializeSensor();
    delay(1000); 
}

void tearDown(void) {
    // nothing to do here...
}


#pragma region haversine_should_return_correct_distance Input Cases
struct HaversineCase {
    double lat1, lon1, lat2, lon2, expected;
    const char *name;
};
static const HaversineCase haversineCases[] = {
    {0, 0, 1, 1, 157250.0, "(null island to 1,1)"},
    {0, 0, 0.00006, 0.00006, 9.43, "(about 9.4 m diagonal)"},
    {39.269776, -7.420798, 39.26888, -7.419779, 130.65, "(campus to dorms)"},
    {39.268572681447154, -7.442518, 39.291345, -7.433142, 2660.0, "(campus to central services)"},
};
HaversineCase hsParams;
#pragma endregion //haversine_should_return_correct_distance Input Cases
void haversine_should_return_correct_distance() {
    float actual = haversine(hsParams.lat1, hsParams.lon1, hsParams.lat2, hsParams.lon2);
    float error = hsParams.expected / actual;
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(.1f, 1, error, hsParams.name); //.1 margin error
}

void readGPS_should_return_realistic_movement()
{
    GPSData lastGPSData;
    char phases[4][2] = {{69, 23}, {34, 43}, {47, 58}, {60, 0}};
    float expected = 0.5f; //500cm
    for (char i = 0; i < 4; i++) {
        setSampleIndex(phases[i][0]);
        while(getSampleIndex() <= phases[i][1]) {
            GPSData newGPSData;
            bool result = readGPS(newGPSData);
            float actual = haversine(lastGPSData.latitude, lastGPSData.longitude, newGPSData.latitude, newGPSData.longitude);
            TEST_ASSERT_TRUE(result);
            TEST_ASSERT_FLOAT_WITHIN(0.1f, expected, actual);
            delay(SAMPLE_INTERVAL + 1);
        }
    }
}

void readGPS_should_return_unrealistic_jump()
{

}

void readGPS_should_return_stationary_period()
{

}

void readGPS_should_return_invalidSample()
{

}

void readGPS_tooFast_fails()
{
    GPSData newGPSData;
    bool result = readGPS(newGPSData);
    TEST_ASSERT_TRUE(result);
    result = readGPS(newGPSData);
    TEST_ASSERT_FALSE(result);
}


int main( int argc, char **argv) {
    UNITY_BEGIN();

    for (const auto &c : haversineCases) {
        hsParams = c;
        RUN_TEST(haversine_should_return_correct_distance);
    }


    RUN_TEST(readGPS_should_return_realistic_movement);
    // RUN_TEST(readGPS_should_return_unrealistic_jump);
    // RUN_TEST(readGPS_should_return_stationary_period);
    // RUN_TEST(readGPS_should_return_invalidSample);
    RUN_TEST(readGPS_tooFast_fails);

    return UNITY_END();
}