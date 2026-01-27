#include "CircularBuffer.hpp"

void initializeBuffer(CircularBuffer* buffer) {
    buffer->ptr = 0;
    buffer->sum = 0;
}

void enqueue(CircularBuffer* buffer, int value){
    buffer->sum -= buffer->data[buffer->ptr];
    buffer->sum += value;

    buffer->data[buffer->ptr] = value;
    buffer->ptr = (buffer->ptr + 1) % BUFFER_SIZE;
}

float getMeanValue(CircularBuffer* buffer) {
    return buffer->sum / BUFFER_SIZE;
}