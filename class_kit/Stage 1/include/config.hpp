#ifndef _CONFIG_H_
#define _CONFIG_H_

// Value 1: use simulated GPS data without the physical module.
// Value 0: acquire GPS coordinates over UART.
#ifndef GPS_SIMULATION
#define GPS_SIMULATION 1
#endif

#define SAMPLE_INTERVAL 500
#define PUBLICATION_INTERVAL 1000

#endif //_CONFIG_H_

