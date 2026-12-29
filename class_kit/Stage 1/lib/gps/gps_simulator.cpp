#include "config.hpp"
#include "gps.hpp"
#include "gps_debug.hpp"
#include "platform.hpp"

#if GPS_SIMULATION == 1

#define ROUTE_COUNT 5
const float ROUTE_LAT[] = { 60.1713,60.1693,60.1728,60.1760,60.1835 };
const float ROUTE_LON[] = { 24.9414,24.9387,24.9330,24.9316,24.9270 };
const float EARTH_RADIUS = 6371000.0;

// ---- Simulation parameters ----
#define TRAM_SPEED_MS      10.0f     // metres per second while moving
#define JITTER_M           3.0f      // max position noise (metres)
#define JUMP_LAT_DEG       0.05f     // unrealistic jump (~5.5 km north)
#define JUMP_LON_DEG      -0.03f     // unrealistic jump (~3.34 km west)


// ---- Scenario (repeats every CYCLE_LEN samples) ----
//  0-24  moving
// 25-34  stationary (stop at a tram stop), jitter only
// 35-44  moving
// 45-47  invalid samples (no fix, tram keeps moving)
// 48-59  moving
//    60  unrealistic jump (flagged valid by the "receiver")
// 61-69  moving
#define CYCLE_LEN 70

GPSData simulated_tram;

// Simulation state
static int leg = 0;
static int direction = 1;
static float along = 0.0f;
static float trueLat = 0.0f;         // noise-free position
static float trueLon = 0.0f;
static unsigned long lastSample = 0;
static unsigned long sampleIndex = 0;

static bool isStationary(int phase) { return phase >= 25 && phase <= 34; }
static bool isInvalid(int phase)    { return phase >= 45 && phase <= 47; }
static bool isJump(int phase)       { return phase == 60; }

int getDeparture() { return (direction == 1) ? leg : leg + 1; }
int getDestination() { return (direction == 1) ? leg + 1 : leg; }

// Metres between two points (haversine)
float haversine(float lat1, float lon1, float lat2, float lon2) {
    float la1 = radians(lat1), lo1 = radians(lon1);
    float la2 = radians(lat2), lo2 = radians(lon2);

    float s_lat = sinf((la2 - la1) / 2.0f);
    float s_lon = sinf((lo2 - lo1) / 2.0f);
    float h = s_lat * s_lat + cosf(la1) * cosf(la2) * s_lon * s_lon;
    float asin_h  = asinf(sqrtf(h));
    float distance = 2.0f * EARTH_RADIUS * asin_h;

    return distance;
}

// Random value in [-1, 1]
static float randomUnit() {
    return random(-1000, 1001) / 1000.0f;
}

void initializeSensor() {
    leg = 0;
    direction = 1;
    along = 0.0f;
    trueLat = ROUTE_LAT[0];
    trueLon = ROUTE_LON[0];
    sampleIndex = 0;
    lastSample = millis();
    randomSeed(42);          // fixed seed: reproducible runs

    simulated_tram.latitude = trueLat;
    simulated_tram.longitude = trueLon;
    simulated_tram.timestamp = millis();
}

// Move the tram 'metres' along the route, bouncing at both ends
void advanceTram(float metres) {
    int from, to;
    float length;

    while (true) {
        from = getDeparture();
        to   = getDestination();
        length = haversine(ROUTE_LAT[from], ROUTE_LON[from], ROUTE_LAT[to], ROUTE_LON[to]);

        float left = length - along;
        if (metres < left) {
            along += metres;
            break;
        }

        metres -= left;
        along = 0.0f;
        leg += direction;

        if (leg < 0 || leg > ROUTE_COUNT - 2) {
            direction = -direction;
            leg = constrain(leg, 0, ROUTE_COUNT - 2);
        }
    }

    float t = (length > 0.0f) ? along / length : 0.0f;
    trueLat = ROUTE_LAT[from] + t * (ROUTE_LAT[to] - ROUTE_LAT[from]);
    trueLon = ROUTE_LON[from] + t * (ROUTE_LON[to] - ROUTE_LON[from]);
}

// Produces one sample every SAMPLE_INTERVAL.
// Returns false if no new sample is due yet.
bool readGPS(GPSData &data) {
    unsigned long now = millis();
    if (now - lastSample < cfg.sampleInterval) {
        return false;
    }
    lastSample = now;

    int phase = sampleIndex % CYCLE_LEN;
    sampleIndex++;

    // The tram moves in every phase except the stop
    if (!isStationary(phase)) {
        advanceTram(TRAM_SPEED_MS * cfg.sampleInterval / 1000.0f); //5m
    }

    // Small position fluctuations (metres -> degrees)
    float latNoise = JITTER_M * randomUnit() / 111320.0f;
    float lonNoise = JITTER_M * randomUnit() / (111320.0f * cosf(radians(trueLat)));

    simulated_tram.latitude  = trueLat + latNoise;
    simulated_tram.longitude = trueLon + lonNoise;

    if (isInvalid(phase)) {
        // Lost fix: no usable coordinates
        simulated_tram.latitude  = 0.0f;
        simulated_tram.longitude = 0.0f;
    }
    else if (isJump(phase)) {
        // Receiver glitch: still flagged valid, but physically impossible
        simulated_tram.latitude += JUMP_LAT_DEG;
        simulated_tram.longitude += JUMP_LON_DEG;
    }

    simulated_tram.timestamp = now;

    data.mode      = "simulated";
    data.latitude  = simulated_tram.latitude;
    data.longitude = simulated_tram.longitude;
    data.timestamp = simulated_tram.timestamp;
    return true;
}

#pragma region DEBUG

void setSampleIndex(int newIndex) {
    sampleIndex = newIndex;
}

int getSampleIndex() { return sampleIndex; }
float getRouteLat(int index) { return ROUTE_LAT[index]; }
float getRouteLon(int index) { return ROUTE_LON[index]; }

#pragma endregion DEBUG

#endif