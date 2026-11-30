#include <stdio.h>
#include "report.h"
#include "file_handler.h"

/*
 * Calculates and prints the Daily Report directly from actual customer
 * records and counter statistics.
 */
void displayDailyReport(const Customer customers[], int customerCount, const Counter counters[]) {
    int totalWaiting = 0;
    int totalServing = 0;
    int totalCompleted = 0;
    int totalCancelled = 0;
    int totalPriority = 0;
    int totalNormal = 0;

    for (int i = 0; i < customerCount; i++) {
        switch (customers[i].status) {
            case STATUS_WAITING:   totalWaiting++;   break;
            case STATUS_SERVING:   totalServing++;   break;
            case STATUS_COMPLETED: totalCompleted++; break;
            case STATUS_CANCELLED: totalCancelled++; break;
            default: break;
        }

        if (customers[i].type == TYPE_PRIORITY) {
            totalPriority++;
        } else if (customers[i].type == TYPE_NORMAL) {
            totalNormal++;
        }
    }

    printf("\n================================================\n");
    printf("                  DAILY REPORT\n");
    printf("================================================\n");
    printf("  Total Registered Customers : %d\n", customerCount);
    printf("  Total Customers Waiting    : %d\n", totalWaiting);
    printf("  Total Customers Serving    : %d\n", totalServing);
    printf("  Total Customers Completed  : %d\n", totalCompleted);
    printf("  Total Cancelled Tokens     : %d\n", totalCancelled);
    printf("------------------------------------------------\n");
    printf("  Total Priority Customers   : %d\n", totalPriority);
    printf("  Total Normal Customers     : %d\n", totalNormal);
    printf("------------------------------------------------\n");
    printf("  Counter 1 Service Count    : %d\n", counters[0].customersServed);
    printf("  Counter 2 Service Count    : %d\n", counters[1].customersServed);
    printf("  Counter 3 Service Count    : %d\n", counters[2].customersServed);
    printf("================================================\n");
}

/* Reads and displays all completed transactions saved in history.dat. */
void displayTransactionHistory(void) {
    ServiceHistory records[MAX_CUSTOMERS];
    int count = 0;

    if (!loadHistoryRecords(records, MAX_CUSTOMERS, &count)) {
        printf("\n  [Error] Unable to read transaction history file.\n");
        return;
    }

    printf("\n==========================================================================================\n");
    printf("                           COMPLETED TRANSACTION HISTORY (%d)\n", count);
    printf("==========================================================================================\n");

    if (count == 0) {
        printf("  No completed transactions recorded yet.\n");
        printf("==========================================================================================\n");
        return;
    }

    printf("  %-7s %-18s %-14s %-16s %-9s %-8s %-19s\n",
           "Token", "Name", "Account No.", "Service", "Type", "Counter", "Completed At");
    printf("------------------------------------------------------------------------------------------\n");

    for (int i = 0; i < count; i++) {
        printf("  %-7s %-18.18s %-14s %-16s %-9s C-%-6d %-19s\n",
               records[i].token,
               records[i].name,
               records[i].accountNumber,
               getServiceName(records[i].service),
               getCustomerTypeName(records[i].type),
               records[i].counterId,
               records[i].completionTime);
    }
    printf("==========================================================================================\n");
}
