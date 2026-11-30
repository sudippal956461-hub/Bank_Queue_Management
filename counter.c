#include <stdio.h>
#include "counter.h"

/* Initializes all 3 bank counters to Available state with 0 customers served. */
void initCounters(Counter counters[]) {
    for (int i = 0; i < NUM_COUNTERS; i++) {
        counters[i].counterId = i + 1;
        counters[i].isAvailable = 1;
        counters[i].currentCustomerIdx = -1;
        counters[i].customersServed = 0;
    }
}

/*
 * Reconstructs counter state and served statistics from loaded customer records.
 * Ensures counters remain consistent with customers.dat after a restart.
 */
void rebuildCountersFromCustomers(Counter counters[], const Customer customers[], int customerCount) {
    initCounters(counters);

    for (int i = 0; i < customerCount; i++) {
        int cid = customers[i].assignedCounter;
        if (cid >= 1 && cid <= NUM_COUNTERS) {
            if (customers[i].status == STATUS_SERVING) {
                counters[cid - 1].isAvailable = 0;
                counters[cid - 1].currentCustomerIdx = i;
            } else if (customers[i].status == STATUS_COMPLETED) {
                counters[cid - 1].customersServed++;
            }
        }
    }
}

/* Returns the 0-based index of the first available counter, or -1 if all are busy. */
int findAvailableCounter(const Counter counters[]) {
    for (int i = 0; i < NUM_COUNTERS; i++) {
        if (counters[i].isAvailable) {
            return i;
        }
    }
    return -1;
}

/* Returns 1 if at least one counter is currently serving a customer. */
int hasBusyCounter(const Counter counters[]) {
    for (int i = 0; i < NUM_COUNTERS; i++) {
        if (!counters[i].isAvailable) {
            return 1;
        }
    }
    return 0;
}

/* Displays the live status of all 3 bank counters. */
void displayCounters(const Counter counters[], const Customer customers[]) {
    printf("\n================================================================================\n");
    printf("                            BANK COUNTERS STATUS\n");
    printf("================================================================================\n");
    printf("  %-10s %-12s %-10s %-20s %-16s %-6s\n",
           "Counter", "Status", "Token", "Customer Name", "Service", "Served");
    printf("--------------------------------------------------------------------------------\n");

    for (int i = 0; i < NUM_COUNTERS; i++) {
        if (counters[i].isAvailable || counters[i].currentCustomerIdx < 0) {
            printf("  Counter %-2d %-12s %-10s %-20s %-16s %-6d\n",
                   counters[i].counterId,
                   "Available",
                   "-",
                   "-",
                   "-",
                   counters[i].customersServed);
        } else {
            const Customer *c = &customers[counters[i].currentCustomerIdx];
            printf("  Counter %-2d %-12s %-10s %-20.20s %-16s %-6d\n",
                   counters[i].counterId,
                   "Busy",
                   c->token,
                   c->name,
                   getServiceName(c->service),
                   counters[i].customersServed);
        }
    }
    printf("================================================================================\n");
}

/*
 * Assigns the next eligible customer to the first available counter.
 * Priority Queue is always checked before Normal Queue.
 * Returns:
 *   1  -> Customer assigned successfully
 *   0  -> No waiting customers in either queue
 *  -1  -> All counters are currently busy
 */
int callNextCustomer(Counter counters[], CircularQueue *priorityQueue,
                     CircularQueue *normalQueue, Customer customers[],
                     int *assignedCounterId, int *assignedCustomerIdx) {
    int counterIdx = findAvailableCounter(counters);
    if (counterIdx == -1) {
        return -1; /* All counters busy */
    }

    int custIdx = -1;
    /* Priority customers are always served before normal customers */
    if (!isEmpty(priorityQueue)) {
        dequeue(priorityQueue, &custIdx);
    } else if (!isEmpty(normalQueue)) {
        dequeue(normalQueue, &custIdx);
    } else {
        return 0; /* Both queues empty */
    }

    counters[counterIdx].isAvailable = 0;
    counters[counterIdx].currentCustomerIdx = custIdx;

    customers[custIdx].status = STATUS_SERVING;
    customers[custIdx].assignedCounter = counters[counterIdx].counterId;

    if (assignedCounterId != NULL) {
        *assignedCounterId = counters[counterIdx].counterId;
    }
    if (assignedCustomerIdx != NULL) {
        *assignedCustomerIdx = custIdx;
    }
    return 1;
}

/*
 * Completes the service at counterId (1..3), frees the counter,
 * updates customer status and completion timestamp, and fills outHistory.
 * Returns 1 on success, 0 if the counter is invalid or already available.
 */
int completeCustomerService(Counter counters[], Customer customers[],
                            int counterId, ServiceHistory *outHistory) {
    if (counterId < 1 || counterId > NUM_COUNTERS) {
        return 0;
    }

    Counter *ctr = &counters[counterId - 1];
    if (ctr->isAvailable || ctr->currentCustomerIdx < 0) {
        return 0; /* Counter is not serving anyone */
    }

    Customer *c = &customers[ctr->currentCustomerIdx];
    c->status = STATUS_COMPLETED;
    getCurrentTimestamp(c->completionTime, sizeof(c->completionTime));

    if (outHistory != NULL) {
        snprintf(outHistory->token, sizeof(outHistory->token), "%s", c->token);
        snprintf(outHistory->name, sizeof(outHistory->name), "%s", c->name);
        snprintf(outHistory->accountNumber, sizeof(outHistory->accountNumber), "%s", c->accountNumber);
        outHistory->service = c->service;
        outHistory->type = c->type;
        outHistory->counterId = ctr->counterId;
        snprintf(outHistory->registrationTime, sizeof(outHistory->registrationTime), "%s", c->registrationTime);
        snprintf(outHistory->completionTime, sizeof(outHistory->completionTime), "%s", c->completionTime);
    }

    ctr->customersServed++;
    ctr->isAvailable = 1;
    ctr->currentCustomerIdx = -1;

    return 1;
}
