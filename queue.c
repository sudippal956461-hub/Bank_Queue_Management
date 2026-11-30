#include <stdio.h>
#include "queue.h"

/*
 * Initializes a circular queue to an empty state.
 * front = 0, rear = -1, size = 0, capacity = MAX_QUEUE_CAPACITY.
 */
void initQueue(CircularQueue *q) {
    if (q == NULL) {
        return;
    }
    q->front = 0;
    q->rear = -1;
    q->size = 0;
    q->capacity = MAX_QUEUE_CAPACITY;
}

/* Returns 1 if the queue has no elements, 0 otherwise. */
int isEmpty(const CircularQueue *q) {
    if (q == NULL) {
        return 1;
    }
    return (q->size == 0);
}

/* Returns 1 if the queue has reached MAX_QUEUE_CAPACITY, 0 otherwise. */
int isFull(const CircularQueue *q) {
    if (q == NULL) {
        return 1;
    }
    return (q->size == q->capacity);
}

/*
 * Enqueue: Adds a customer index at the rear of the circular queue.
 * Circular indexing formula: rear = (rear + 1) % capacity
 * When rear reaches the end of the array (capacity - 1), adding 1 and taking
 * modulo capacity wraps rear back to index 0 if space is available at the front.
 * Returns 1 on success, 0 on queue overflow.
 */
int enqueue(CircularQueue *q, int customerIndex) {
    if (q == NULL || isFull(q)) {
        return 0; /* Queue Overflow */
    }
    q->rear = (q->rear + 1) % q->capacity;
    q->items[q->rear] = customerIndex;
    q->size++;
    return 1;
}

/*
 * Dequeue: Removes and returns the front customer index (FIFO order).
 * Circular indexing formula: front = (front + 1) % capacity
 * Returns 1 on success, 0 on queue underflow.
 */
int dequeue(CircularQueue *q, int *customerIndex) {
    if (q == NULL || isEmpty(q)) {
        return 0; /* Queue Underflow */
    }
    if (customerIndex != NULL) {
        *customerIndex = q->items[q->front];
    }
    q->front = (q->front + 1) % q->capacity;
    q->size--;

    /* Reset front and rear cleanly when the queue becomes empty */
    if (q->size == 0) {
        q->front = 0;
        q->rear = -1;
    }
    return 1;
}

/*
 * Peek: Reads the front customer index without removing it from the queue.
 * Returns 1 on success, 0 if the queue is empty.
 */
int peek(const CircularQueue *q, int *customerIndex) {
    if (q == NULL || isEmpty(q)) {
        return 0;
    }
    if (customerIndex != NULL) {
        *customerIndex = q->items[q->front];
    }
    return 1;
}

/*
 * Removes a specific customerIndex from anywhere in the circular queue
 * while preserving the FIFO order of all remaining customers.
 * Used when a waiting customer cancels their token.
 * Returns 1 if found and removed, 0 otherwise.
 */
int removeFromQueue(CircularQueue *q, int customerIndex) {
    if (q == NULL || isEmpty(q)) {
        return 0;
    }

    int temp[MAX_QUEUE_CAPACITY];
    int newSize = 0;
    int found = 0;

    /* Traverse all active elements in FIFO order using circular indexing */
    for (int i = 0; i < q->size; i++) {
        int idx = (q->front + i) % q->capacity;
        if (q->items[idx] == customerIndex && !found) {
            found = 1; /* Skip this element to remove it */
        } else {
            temp[newSize++] = q->items[idx];
        }
    }

    if (!found) {
        return 0;
    }

    /* Rebuild the circular array starting cleanly at index 0 */
    for (int i = 0; i < newSize; i++) {
        q->items[i] = temp[i];
    }
    q->front = 0;
    q->size = newSize;
    q->rear = (newSize == 0) ? -1 : (newSize - 1);

    return 1;
}

/*
 * Returns the 1-based waiting position of customerIndex in the queue.
 * Returns 0 if the customer is not found in the queue.
 */
int getQueuePosition(const CircularQueue *q, int customerIndex) {
    if (q == NULL || isEmpty(q)) {
        return 0;
    }
    for (int i = 0; i < q->size; i++) {
        int idx = (q->front + i) % q->capacity;
        if (q->items[idx] == customerIndex) {
            return i + 1; /* 1-based position */
        }
    }
    return 0;
}

/*
 * Displays all customers currently waiting in the given circular queue
 * in strict FIFO order from front to rear.
 */
void displayQueue(const CircularQueue *q, const Customer customers[], const char *queueTitle) {
    printf("\n--------------------------------------------------------------------------------\n");
    printf("  %s (Waiting: %d / Capacity: %d)\n", queueTitle, q->size, q->capacity);
    printf("--------------------------------------------------------------------------------\n");

    if (isEmpty(q)) {
        printf("  [Queue is empty]\n");
        printf("--------------------------------------------------------------------------------\n");
        return;
    }

    printf("  %-4s %-8s %-20s %-16s %-18s\n",
           "Pos", "Token", "Customer Name", "Account No.", "Service");
    printf("--------------------------------------------------------------------------------\n");

    for (int i = 0; i < q->size; i++) {
        int arrayPos = (q->front + i) % q->capacity;
        int custIdx = q->items[arrayPos];
        const Customer *c = &customers[custIdx];

        printf("  %-4d %-8s %-20.20s %-16s %-18s\n",
               i + 1,
               c->token,
               c->name,
               c->accountNumber,
               getServiceName(c->service));
    }
    printf("--------------------------------------------------------------------------------\n");
}
