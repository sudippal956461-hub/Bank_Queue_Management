#ifndef COUNTER_H
#define COUNTER_H

#include "customer.h"
#include "queue.h"

#define NUM_COUNTERS 3

/* Represents a single bank service counter */
typedef struct {
    int counterId;          /* 1, 2, or 3 */
    int isAvailable;        /* 1 = Available, 0 = Busy */
    int currentCustomerIdx; /* Index in customers[] array, -1 if idle */
    int customersServed;    /* Total completed services at this counter */
} Counter;

/* Counter initialization and state recovery */
void initCounters(Counter counters[]);
void rebuildCountersFromCustomers(Counter counters[], const Customer customers[], int customerCount);

/* Counter operations */
int findAvailableCounter(const Counter counters[]);
int hasBusyCounter(const Counter counters[]);
void displayCounters(const Counter counters[], const Customer customers[]);
int callNextCustomer(Counter counters[], CircularQueue *priorityQueue,
                     CircularQueue *normalQueue, Customer customers[],
                     int *assignedCounterId, int *assignedCustomerIdx);
int completeCustomerService(Counter counters[], Customer customers[],
                            int counterId, ServiceHistory *outHistory);

#endif /* COUNTER_H */
