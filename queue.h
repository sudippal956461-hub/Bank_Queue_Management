#ifndef QUEUE_H
#define QUEUE_H

#include "customer.h"

/* Maximum number of customers that can wait in a single circular queue */
#define MAX_QUEUE_CAPACITY 50

/*
 * Circular Array Queue:
 * Uses a fixed-size array with wrap-around indexing via modulo (% capacity).
 * Stores indices pointing to elements in the main customers[] array.
 */
typedef struct {
    int items[MAX_QUEUE_CAPACITY];
    int front;
    int rear;
    int size;
    int capacity;
} CircularQueue;

/* Core Circular Queue Operations */
void initQueue(CircularQueue *q);
int isEmpty(const CircularQueue *q);
int isFull(const CircularQueue *q);
int enqueue(CircularQueue *q, int customerIndex);
int dequeue(CircularQueue *q, int *customerIndex);
int peek(const CircularQueue *q, int *customerIndex);

/* Queue inspection and management helpers */
int removeFromQueue(CircularQueue *q, int customerIndex);
int getQueuePosition(const CircularQueue *q, int customerIndex);
void displayQueue(const CircularQueue *q, const Customer customers[], const char *queueTitle);

#endif /* QUEUE_H */
