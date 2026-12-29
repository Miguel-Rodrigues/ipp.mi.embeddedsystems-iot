#define GPS_SIMULATION 1

#include <unity.h>
#include "config.hpp"
#include "gps.hpp"
#include "gps_debug.hpp"
#include "platform.hpp"

// Max distance between two samples caused by noise alone (+-3 m per axis)
static const float NOISE_TOL_M = 8.5f;
// Max distance between one sample and the true position
static const float SINGLE_NOISE_M = 4.3f;

#pragma region Helpers

// Metres the tram moves per sample (10 m/s)
static float stepM() { return 10.0f * cfg.sampleInterval / 1000.0f; }

static GPSData nextSample() {
    delay(cfg.sampleInterval + 1);
    GPSData data;
    TEST_ASSERT_TRUE(readGPS(data));
    return data;
}

static float dist(const GPSData &a, const GPSData &b) {
    return haversine(a.latitude, a.longitude, b.latitude, b.longitude);
}

static float distToPoint(const GPSData &d, int index) {
    return haversine(d.latitude, d.longitude, getRouteLat(index), getRouteLon(index));
}

#pragma endregion

void setUp(void) {
    setDefaultSettings();
    initializeSensor();
}

void tearDown(void) {
    // nothing to do here...
}

#pragma region Haversine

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

void test_haversine_correct_distance() {
    float actual = haversine(hsParams.lat1, hsParams.lon1, hsParams.lat2, hsParams.lon2);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.1f * hsParams.expected, hsParams.expected, actual, hsParams.name); // 10% margin
}

#pragma endregion

// ---- Scenario (repeats every 70 samples) ----
//  0-24  moving
// 25-34  stationary (stop at a tram stop), jitter only
// 35-44  moving
// 45-47  invalid samples (no fix, tram keeps moving)
// 48-59  moving
//    60  unrealistic jump (flagged valid by the "receiver")
// 61-69  moving

#pragma region Scenario

void test_realistic_movement() {
    const int phases[4][2] = {{0, 24}, {35, 44}, {48, 59}, {61, 69}};

    for (int i = 0; i < 4; i++) {
        GPSData last;
        bool hasPrevious = false;
        setSampleIndex(phases[i][0]);

        do {
            int from = getDeparture();
            int to = getDestination();

            GPSData current = nextSample();
            bool sameLeg = from == getDeparture() && to == getDestination();

            if (hasPrevious) {
                TEST_ASSERT_FLOAT_WITHIN(NOISE_TOL_M, stepM(), dist(last, current));

                // Closer to the destination, further from the departure
                if (sameLeg) {
                    TEST_ASSERT_LESS_OR_EQUAL_FLOAT(distToPoint(last, to) + NOISE_TOL_M, distToPoint(current, to));
                    TEST_ASSERT_GREATER_OR_EQUAL_FLOAT(distToPoint(last, from) - NOISE_TOL_M, distToPoint(current, from));
                }
            }

            last = current;
            hasPrevious = true;
        } while (getSampleIndex() <= phases[i][1]);
    }
}

void test_stationary() {
    setSampleIndex(25);
    GPSData first = nextSample();
    while (getSampleIndex() <= 34) {
        GPSData current = nextSample();
        TEST_ASSERT_FLOAT_WITHIN(NOISE_TOL_M, 0, dist(first, current));
    }
}

void test_invalidSample() {
    setSampleIndex(45);
    do {
        GPSData data = nextSample();
        TEST_ASSERT_EQUAL_FLOAT(0, data.latitude);
        TEST_ASSERT_EQUAL_FLOAT(0, data.longitude);
    } while (getSampleIndex() <= 47);
}

void test_keeps_moving_without_fix() {
    setSampleIndex(44);
    GPSData before = nextSample();
    for (int i = 0; i < 3; i++) nextSample();
    GPSData after = nextSample();
    TEST_ASSERT_FLOAT_WITHIN(NOISE_TOL_M, 4 * stepM(), dist(before, after));
}

void test_unrealistic_jump() {
    GPSData before = nextSample();
    setSampleIndex(60);
    GPSData after = nextSample();
    TEST_ASSERT_FLOAT_NOT_WITHIN(1000, stepM(), dist(before, after));
}

void test_recovers_after_jump() {
    setSampleIndex(59);
    GPSData before = nextSample();
    nextSample(); // jump
    GPSData after = nextSample();
    TEST_ASSERT_FLOAT_WITHIN(NOISE_TOL_M, 2 * stepM(), dist(before, after));
}

void test_scenario_repeats() {
    setSampleIndex(70 + 45);
    GPSData data = nextSample();
    TEST_ASSERT_EQUAL_FLOAT(0, data.latitude);
    TEST_ASSERT_EQUAL_FLOAT(0, data.longitude);
}

#pragma endregion

#pragma region General behaviour

void test_starts_at_first_point() {
    GPSData data = nextSample();
    TEST_ASSERT_FLOAT_WITHIN(stepM() + SINGLE_NOISE_M, 0, distToPoint(data, 0));
    TEST_ASSERT_EQUAL_STRING("simulated", data.mode.c_str());
}

void test_timestamp_advances() {
    GPSData a = nextSample();
    GPSData b = nextSample();
    TEST_ASSERT_TRUE(b.timestamp - a.timestamp >= cfg.sampleInterval);
}

void test_early_read_does_not_consume_sample() {
    nextSample();
    int index = getSampleIndex();
    GPSData data;
    TEST_ASSERT_FALSE(readGPS(data));
    TEST_ASSERT_EQUAL_INT(index, getSampleIndex());
}

void test_same_seed_same_sequence() {
    GPSData a = nextSample();
    initializeSensor();
    GPSData b = nextSample();
    TEST_ASSERT_EQUAL_FLOAT(a.latitude, b.latitude);
    TEST_ASSERT_EQUAL_FLOAT(a.longitude, b.longitude);
}

void test_reverses_at_route_end() {
    advanceTram(2100); // the route is about 2 km long
    TEST_ASSERT_EQUAL_INT(4, getDeparture());
    TEST_ASSERT_EQUAL_INT(3, getDestination());

    advanceTram(2000); // back to the start, reverses again
    TEST_ASSERT_EQUAL_INT(0, getDeparture());
    TEST_ASSERT_EQUAL_INT(1, getDestination());
}

#pragma endregion

int main(int argc, char **argv) {
    UNITY_BEGIN();

    for (const auto &c : haversineCases) {
        hsParams = c;
        RUN_TEST(test_haversine_correct_distance);
    }

    RUN_TEST(test_realistic_movement);
    RUN_TEST(test_stationary);
    RUN_TEST(test_invalidSample);
    RUN_TEST(test_keeps_moving_without_fix);
    RUN_TEST(test_unrealistic_jump);
    RUN_TEST(test_recovers_after_jump);
    RUN_TEST(test_scenario_repeats);

    RUN_TEST(test_starts_at_first_point);
    RUN_TEST(test_timestamp_advances);
    RUN_TEST(test_early_read_does_not_consume_sample);
    RUN_TEST(test_same_seed_same_sequence);
    RUN_TEST(test_reverses_at_route_end);

    return UNITY_END();
}
