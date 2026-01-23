#ifndef CIRCULARBUFFER_H
#define CIRCULARBUFFER_H

#define BUFFER_SIZE 0xF

typedef struct{
    int data[BUFFER_SIZE];
    int ptr;
    int sum;
} CircularBuffer;

void initializeBuffer(CircularBuffer* buffer);
void enqueue(CircularBuffer* buffer, int value);
float getMeanValue(CircularBuffer* buffer);

#endif