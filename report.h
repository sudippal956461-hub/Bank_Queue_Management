#ifndef REPORT_H
#define REPORT_H

#include "customer.h"
#include "counter.h"

/* Generates and displays the daily summary report from actual records */
void displayDailyReport(const Customer customers[], int customerCount, const Counter counters[]);

/* Reads and displays completed service history from history.dat */
void displayTransactionHistory(void);

#endif /* REPORT_H */
