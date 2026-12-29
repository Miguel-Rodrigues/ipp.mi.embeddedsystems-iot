#ifndef _GPS_DEGUG_H_
#define _GPS_DEGUG_H_

void setSampleIndex(int newIndex);
int getSampleIndex();
float haversine(float lat1, float lon1, float lat2, float lon2);
void advanceTram(float metres);

int getDeparture();
int getDestination();
float getRouteLat(int index);
float getRouteLon(int index);

#endif //_GPS_DEGUG_H_
