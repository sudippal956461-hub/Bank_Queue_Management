#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define MKDIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#define MKDIR(path) mkdir(path, 0755)
#endif

#include "file_handler.h"

/* Ensures the data/ directory exists before reading or writing files. */
void ensureDataDirectory(void) {
    MKDIR(DATA_DIR);
}

/*
 * Loads application settings (nextTokenNumber, avgServiceTimeMinutes)
 * from settings.dat using text file I/O (fscanf).
 * If the file does not exist, initializes default settings.
 */
int loadSettings(AppSettings *settings) {
    if (settings == NULL) {
        return 0;
    }

    ensureDataDirectory();
    settings->nextTokenNumber = 1;
    settings->avgServiceTimeMinutes = DEFAULT_AVG_SERVICE_TIME;

    FILE *fp = fopen(SETTINGS_FILE, "r");
    if (fp == NULL) {
        /* First run: create default settings file */
        return saveSettings(settings);
    }

    int nextTok = 1;
    int avgTime = DEFAULT_AVG_SERVICE_TIME;
    if (fscanf(fp, "nextTokenNumber=%d\navgServiceTimeMinutes=%d", &nextTok, &avgTime) == 2) {
        if (nextTok >= 1) {
            settings->nextTokenNumber = nextTok;
        }
        if (avgTime >= 1) {
            settings->avgServiceTimeMinutes = avgTime;
        }
    }

    fclose(fp);
    return 1;
}

/*
 * Saves application settings to settings.dat using a temporary file and rename()
 * to prevent data corruption on unexpected exit.
 */
int saveSettings(const AppSettings *settings) {
    if (settings == NULL) {
        return 0;
    }

    ensureDataDirectory();
    const char *tempFile = "data/settings.tmp";
    FILE *fp = fopen(tempFile, "w");
    if (fp == NULL) {
        return 0;
    }

    fprintf(fp, "nextTokenNumber=%d\n", settings->nextTokenNumber);
    fprintf(fp, "avgServiceTimeMinutes=%d\n", settings->avgServiceTimeMinutes);
    fclose(fp);

    remove(SETTINGS_FILE);
    if (rename(tempFile, SETTINGS_FILE) != 0) {
        return 0;
    }
    return 1;
}

/*
 * Loads all customer records from customers.dat (binary format).
 * Uses fseek() to check file size safely before reading with fread().
 * Missing file is handled gracefully with *count = 0.
 */
int loadCustomers(Customer customers[], int maxCustomers, int *count) {
    if (customers == NULL || count == NULL) {
        return 0;
    }

    ensureDataDirectory();
    *count = 0;

    FILE *fp = fopen(CUSTOMERS_FILE, "rb");
    if (fp == NULL) {
        /* No saved customer records yet */
        return 1;
    }

    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return 0;
    }

    long fileSize = ftell(fp);
    if (fileSize <= 0) {
        fclose(fp);
        return 1;
    }

    fseek(fp, 0, SEEK_SET);

    int totalRecords = (int)(fileSize / (long)sizeof(Customer));
    if (totalRecords > maxCustomers) {
        totalRecords = maxCustomers;
    }

    size_t readCount = fread(customers, sizeof(Customer), (size_t)totalRecords, fp);
    *count = (int)readCount;

    fclose(fp);
    return 1;
}

/*
 * Saves all customer records to customers.dat using fwrite() and atomic rename().
 * Overwrites the snapshot cleanly so restarting never duplicates records.
 */
int saveCustomers(const Customer customers[], int count) {
    if (customers == NULL && count > 0) {
        return 0;
    }

    ensureDataDirectory();
    const char *tempFile = "data/customers.tmp";
    FILE *fp = fopen(tempFile, "wb");
    if (fp == NULL) {
        return 0;
    }

    if (count > 0) {
        size_t written = fwrite(customers, sizeof(Customer), (size_t)count, fp);
        if ((int)written != count) {
            fclose(fp);
            remove(tempFile);
            return 0;
        }
    }

    fclose(fp);

    remove(CUSTOMERS_FILE);
    if (rename(tempFile, CUSTOMERS_FILE) != 0) {
        return 0;
    }
    return 1;
}

/* Appends a single completed ServiceHistory record to history.dat. */
int appendHistoryRecord(const ServiceHistory *record) {
    if (record == NULL) {
        return 0;
    }

    ensureDataDirectory();
    FILE *fp = fopen(HISTORY_FILE, "ab");
    if (fp == NULL) {
        return 0;
    }

    size_t written = fwrite(record, sizeof(ServiceHistory), 1, fp);
    fclose(fp);
    return (written == 1);
}

/* Loads completed service history records from history.dat. */
int loadHistoryRecords(ServiceHistory records[], int maxRecords, int *count) {
    if (records == NULL || count == NULL) {
        return 0;
    }

    ensureDataDirectory();
    *count = 0;

    FILE *fp = fopen(HISTORY_FILE, "rb");
    if (fp == NULL) {
        return 1;
    }

    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return 0;
    }

    long fileSize = ftell(fp);
    if (fileSize <= 0) {
        fclose(fp);
        return 1;
    }

    fseek(fp, 0, SEEK_SET);

    int totalRecords = (int)(fileSize / (long)sizeof(ServiceHistory));
    if (totalRecords > maxRecords) {
        totalRecords = maxRecords;
    }

    size_t readCount = fread(records, sizeof(ServiceHistory), (size_t)totalRecords, fp);
    *count = (int)readCount;

    fclose(fp);
    return 1;
}

/*
 * Rebuilds the Priority and Normal circular queues on program startup
 * from customers whose status is STATUS_WAITING.
 */
void rebuildQueuesFromCustomers(const Customer customers[], int count,
                                CircularQueue *priorityQueue,
                                CircularQueue *normalQueue) {
    initQueue(priorityQueue);
    initQueue(normalQueue);

    for (int i = 0; i < count; i++) {
        if (customers[i].status == STATUS_WAITING) {
            if (customers[i].type == TYPE_PRIORITY) {
                enqueue(priorityQueue, i);
            } else {
                enqueue(normalQueue, i);
            }
        }
    }
}
