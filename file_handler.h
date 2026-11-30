#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include "customer.h"
#include "queue.h"

#define DATA_DIR "data"
#define CUSTOMERS_FILE "data/customers.dat"
#define HISTORY_FILE "data/history.dat"
#define SETTINGS_FILE "data/settings.dat"

#define DEFAULT_AVG_SERVICE_TIME 5

/* Persistent application configuration */
typedef struct {
    int nextTokenNumber;
    int avgServiceTimeMinutes;
} AppSettings;

/* Directory and settings management */
void ensureDataDirectory(void);
int loadSettings(AppSettings *settings);
int saveSettings(const AppSettings *settings);

/* Customer record persistence (binary file with atomic rename) */
int loadCustomers(Customer customers[], int maxCustomers, int *count);
int saveCustomers(const Customer customers[], int count);

/* Completed service history persistence */
int appendHistoryRecord(const ServiceHistory *record);
int loadHistoryRecords(ServiceHistory records[], int maxRecords, int *count);

/* Rebuilds waiting queues from loaded customer records on startup */
void rebuildQueuesFromCustomers(const Customer customers[], int count,
                                CircularQueue *priorityQueue,
                                CircularQueue *normalQueue);

#endif /* FILE_HANDLER_H */
