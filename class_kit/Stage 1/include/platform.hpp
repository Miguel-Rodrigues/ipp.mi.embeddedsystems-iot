#pragma once
#ifdef ARDUINO
    #include <Arduino.h>
#else
    //Fallback macros for running the code locally
    #include <chrono>
    #include <cmath>
    #include <cstdlib>

    using namespace std;

    inline unsigned long millis()
    {
        return static_cast<unsigned long>(
            std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()
            ).count()
        );
    }

    inline long random(long min, long max)
    {
        return min + (std::rand() % (max - min));
    }

    inline void randomSeed(unsigned long seed)
    {
        std::srand(seed);
    }

    #ifdef _WIN32
    #include <windows.h>
        inline void delay(unsigned long ms)
        {
            Sleep(ms);
        }
    #else
        #include <unistd.h>
        inline void delay(unsigned long ms)
        {
            usleep(ms * 1000); // takes microseconds
        }
    #endif

    //copied from Arduino.h
        #define DEG_TO_RAD 0.017453292519943295769236907684886
        #define radians(deg) ((deg)*DEG_TO_RAD)
    #define constrain(amt,low,high) ((amt)<(low)?(low):((amt)>(high)?(high):(amt)))
#endif