#ifndef _PLATFORM_H_
#define _PLATFORM_H_

#ifdef ENV_UNIT_TESTS
    //Fallback macros for running the code locally
    #include <chrono>
    #include <cmath>
    #include <cstdlib>
    
    using namespace std;

    inline int restartCount = 0;
    #define RestartDevice() restartCount++
    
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
        #include <chrono>
        #include <thread>
        inline void delay(unsigned long ms)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(ms));  // 500 ms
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
#else
    #include <Arduino.h>
    #define RestartDevice() ESP.restart()
#endif
#endif //_PLATFORM_H_