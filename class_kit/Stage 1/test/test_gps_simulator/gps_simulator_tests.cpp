#define GPS_SIMULATION 1

#include <unity.h>
#include "config.hpp"
#include "gps.hpp"
#include "gps_debug.hpp"
#include "platform.hpp"

void setUp(void) {
    initializeSensor();
    setDefaultSettings();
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

// ---- Scenario (repeats every CYCLE_LEN samples) ----
//  0-24  moving
// 25-34  stationary (stop at a tram stop), jitter only
// 35-44  moving
// 45-47  invalid samples (no fix, tram keeps moving)
// 48-59  moving
//    60  unrealistic jump (flagged valid by the "receiver")
// 61-69  moving

void readGPS_should_return_realistic_movement()
{
    GPSData lastGPSData;
    GPSData newGPSData;

    const float expected = 5; //5m
    const float margin = 5;   //5m margin
    bool has_previous_reading = false;
    char phases[4][2] = {{0, 24}, {35, 44}, {48, 59}, {61, 69}};

    for (char i = 0; i < 4; i++) {
        setSampleIndex(phases[i][0]);
        do {
            GPSData newGPSData;
            int from = getDeparture();
            int to = getDeparture();
            float fromLat = getRouteLat(from);
            float fromLon = getRouteLon(from);
            float toLat = getRouteLat(to);
            float toLon = getRouteLon(to);

            bool result = readGPS(newGPSData);
            TEST_ASSERT_TRUE(result);

            if (has_previous_reading) {
                float actual = haversine(lastGPSData.latitude, lastGPSData.longitude, newGPSData.latitude, newGPSData.longitude);

                //Checks if the tram movement is realistic (5m/s ±1m)
                TEST_ASSERT_FLOAT_WITHIN(margin, expected, actual);

                //Checks if the tram goes further from the departure point to the destination on every step.
                float lastToDistance = haversine(lastGPSData.latitude, lastGPSData.longitude,toLat, toLon);
                float newToDistance = haversine(newGPSData.latitude, newGPSData.longitude, toLat, toLon);
                float lastFromDistance = haversine(lastGPSData.latitude, lastGPSData.longitude,toLat, fromLon);
                float newFromDistance = haversine(newGPSData.latitude, newGPSData.longitude, toLat, fromLon);
                TEST_ASSERT_LESS_OR_EQUAL_FLOAT(newToDistance, lastToDistance);
                TEST_ASSERT_GREATER_OR_EQUAL_FLOAT(newFromDistance, lastFromDistance);
            }

            lastGPSData = newGPSData;
            has_previous_reading = true;
            delay(cfg.sampleInterval + 1);
        } while(getSampleIndex() <= phases[i][1]);
    }
}

void readGPS_should_return_unrealistic_jump()
{
    GPSData lastGPSData;
    GPSData newGPSData;
    const float expected = 5; //5m
    const float margin = 1000; //1km margin

    bool result = readGPS(lastGPSData);
    TEST_ASSERT_TRUE(result);
    
    setSampleIndex(60);
    delay(cfg.sampleInterval + 1);
    
    result = readGPS(newGPSData);
    TEST_ASSERT_TRUE(result);

    float actual = haversine(lastGPSData.latitude, lastGPSData.longitude, newGPSData.latitude, newGPSData.longitude);
    TEST_ASSERT_FLOAT_NOT_WITHIN(margin, expected, actual); // Checks if the next step is erratic with more than 1km difference
}

void readGPS_should_return_stationary()
{
    GPSData firstGPSData;

    char phases[2] = {25, 34};
    bool has_previous_reading=false;
    const float margin = 6;   //6m margin
    const float expected = 0; //stationary
    setSampleIndex(phases[0]);
    do {
        GPSData newGPSData;
        bool result = readGPS(newGPSData);
        TEST_ASSERT_TRUE(result);
        if (has_previous_reading) {
            float actual = haversine(firstGPSData.latitude, firstGPSData.longitude, newGPSData.latitude, newGPSData.longitude);
            TEST_ASSERT_FLOAT_WITHIN(margin, expected, actual); // Checks if the rest of the steps are stationary compared to the first
        } else {
            firstGPSData = newGPSData;
            has_previous_reading = true;
        }

        delay( + 1);
    } while(getSampleIndex() <= phases[1]);
}

void readGPS_should_return_invalidSample()
{
    char phases[2] = {45, 47};
    setSampleIndex(phases[0]);
    do {
        GPSData newGPSData;
        bool result = readGPS(newGPSData);
        TEST_ASSERT_TRUE(result);
        TEST_ASSERT_EQUAL_FLOAT(0, newGPSData.latitude); //latitude and longitude should be 0
        TEST_ASSERT_EQUAL_FLOAT(0, newGPSData.longitude);
        delay(cfg.sampleInterval + 1);
    } while(getSampleIndex() <= phases[1]);
}

void readGPS_tooFast_fails()
{
    GPSData newGPSData;
    bool result = readGPS(newGPSData);
    TEST_ASSERT_TRUE(result);
    result = readGPS(newGPSData);
    TEST_ASSERT_FALSE(result); //not waiting for next response should fail
}


int main( int argc, char **argv) {
    UNITY_BEGIN();
    for (const auto &c : haversineCases) {
        hsParams = c;
        RUN_TEST(haversine_should_return_correct_distance);
    }


    RUN_TEST(readGPS_should_return_realistic_movement);
    RUN_TEST(readGPS_should_return_unrealistic_jump);
    RUN_TEST(readGPS_should_return_stationary);
    RUN_TEST(readGPS_should_return_invalidSample);
    RUN_TEST(readGPS_tooFast_fails);

    return UNITY_END();
}