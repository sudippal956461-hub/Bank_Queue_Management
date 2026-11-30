#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "customer.h"

/* Converts ServiceCategory enum to a readable string. */
const char *getServiceName(ServiceCategory service) {
    switch (service) {
        case SERVICE_CASH_DEPOSIT:    return "Cash Deposit";
        case SERVICE_CASH_WITHDRAWAL: return "Cash Withdrawal";
        case SERVICE_PASSBOOK_UPDATE: return "Passbook Update";
        case SERVICE_ACCOUNT_ENQUIRY: return "Account Enquiry";
        default:                      return "Unknown";
    }
}

/* Converts CustomerType enum to a readable string. */
const char *getCustomerTypeName(CustomerType type) {
    switch (type) {
        case TYPE_NORMAL:   return "Normal";
        case TYPE_PRIORITY: return "Priority";
        default:            return "Unknown";
    }
}

/* Converts CustomerStatus enum to a readable string. */
const char *getStatusName(CustomerStatus status) {
    switch (status) {
        case STATUS_WAITING:   return "Waiting";
        case STATUS_SERVING:   return "Serving";
        case STATUS_COMPLETED: return "Completed";
        case STATUS_CANCELLED: return "Cancelled";
        default:               return "Unknown";
    }
}

/* Writes the current local date and time into buffer (YYYY-MM-DD HH:MM:SS). */
void getCurrentTimestamp(char *buffer, int bufferSize) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    if (t != NULL) {
        strftime(buffer, (size_t)bufferSize, "%Y-%m-%d %H:%M:%S", t);
    } else {
        snprintf(buffer, (size_t)bufferSize, "N/A");
    }
}

/*
 * Validates customer name:
 * Must be non-empty, contain at least one alphabetic character,
 * and contain only letters, spaces, dots, or hyphens.
 */
int isValidName(const char *name) {
    if (name == NULL || strlen(name) == 0) {
        return 0;
    }
    int hasAlpha = 0;
    for (int i = 0; name[i] != '\0'; i++) {
        unsigned char ch = (unsigned char)name[i];
        if (isalpha(ch)) {
            hasAlpha = 1;
        } else if (ch != ' ' && ch != '.' && ch != '-') {
            return 0;
        }
    }
    return hasAlpha;
}

/*
 * Validates account number:
 * Must consist solely of digits and be between 6 and 18 characters long.
 */
int isValidAccountNumber(const char *accountNumber) {
    if (accountNumber == NULL) {
        return 0;
    }
    size_t len = strlen(accountNumber);
    if (len < 6 || len > 18) {
        return 0;
    }
    for (size_t i = 0; i < len; i++) {
        if (!isdigit((unsigned char)accountNumber[i])) {
            return 0;
        }
    }
    return 1;
}

/* Converts a string to uppercase in place (useful for token comparison). */
void toUpperCaseStr(char *str) {
    if (str == NULL) {
        return;
    }
    for (int i = 0; str[i] != '\0'; i++) {
        str[i] = (char)toupper((unsigned char)str[i]);
    }
}

/*
 * Safely reads a line of input from stdin, strips trailing newline,
 * and flushes excess characters if the user typed more than buffer size.
 */
void readSafeLine(char *buffer, int size) {
    if (buffer == NULL || size <= 0) {
        return;
    }
    if (fgets(buffer, size, stdin) == NULL) {
        buffer[0] = '\0';
        return;
    }

    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
    } else {
        /* Clear remaining characters from stdin buffer */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }

    /* Trim leading and trailing whitespace */
    int start = 0;
    while (buffer[start] != '\0' && isspace((unsigned char)buffer[start])) {
        start++;
    }
    int end = (int)strlen(buffer) - 1;
    while (end >= start && isspace((unsigned char)buffer[end])) {
        end--;
    }

    int j = 0;
    for (int i = start; i <= end; i++) {
        buffer[j++] = buffer[i];
    }
    buffer[j] = '\0';
}

/*
 * Prompts the user for an integer within [minVal, maxVal].
 * Repeats until valid numeric input is entered.
 */
int readIntInRange(const char *prompt, int minVal, int maxVal) {
    char line[64];
    int value;
    char extra;

    while (1) {
        printf("%s", prompt);
        readSafeLine(line, sizeof(line));

        if (strlen(line) == 0) {
            printf("  [Error] Input cannot be empty. Please enter a number (%d-%d).\n", minVal, maxVal);
            continue;
        }

        if (sscanf(line, "%d %c", &value, &extra) == 1) {
            if (value >= minVal && value <= maxVal) {
                return value;
            }
        }
        printf("  [Error] Invalid input. Please enter a number between %d and %d.\n", minVal, maxVal);
    }
}

/* Clears the console screen. */
void clearScreen(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

/* Pauses execution until the user presses Enter. */
void pauseScreen(void) {
    char dummy[8];
    printf("\nPress Enter to continue...");
    readSafeLine(dummy, sizeof(dummy));
}

/* Searches customers[] by token (case-insensitive). Returns index or -1. */
int findCustomerByToken(const Customer customers[], int count, const char *token) {
    char target[MAX_TOKEN_LEN];
    snprintf(target, sizeof(target), "%s", token);
    toUpperCaseStr(target);

    for (int i = 0; i < count; i++) {
        if (strcmp(customers[i].token, target) == 0) {
            return i;
        }
    }
    return -1;
}

/*
 * Searches customers[] by account number.
 * Searches from most recent to oldest so the latest registration is returned first.
 * Returns index or -1 if not found.
 */
int findCustomerByAccount(const Customer customers[], int count, const char *accountNumber) {
    for (int i = count - 1; i >= 0; i--) {
        if (strcmp(customers[i].accountNumber, accountNumber) == 0) {
            return i;
        }
    }
    return -1;
}

/*
 * Checks whether an account number already has an active token
 * (Waiting or Serving) to prevent duplicate active registrations.
 */
int isAccountCurrentlyActive(const Customer customers[], int count, const char *accountNumber) {
    for (int i = 0; i < count; i++) {
        if (strcmp(customers[i].accountNumber, accountNumber) == 0) {
            if (customers[i].status == STATUS_WAITING || customers[i].status == STATUS_SERVING) {
                return 1;
            }
        }
    }
    return 0;
}

/* Prints a formatted bank token slip for the customer. */
void printTokenSlip(const Customer *c, int queuePosition) {
    printf("\n================================================\n");
    printf("                BANK TOKEN SLIP\n");
    printf("================================================\n");
    printf("  Token Number    : %s\n", c->token);
    printf("  Customer Name   : %s\n", c->name);
    printf("  Account Number  : %s\n", c->accountNumber);
    printf("  Service         : %s\n", getServiceName(c->service));
    printf("  Customer Type   : %s\n", getCustomerTypeName(c->type));
    printf("  Current Status  : %s\n", getStatusName(c->status));
    if (c->status == STATUS_WAITING && queuePosition > 0) {
        printf("  Queue Position  : %d\n", queuePosition);
    } else if (c->status == STATUS_SERVING) {
        printf("  Assigned Counter: Counter %d\n", c->assignedCounter);
    }
    printf("  Registered At   : %s\n", c->registrationTime);
    printf("================================================\n");
}

/* Prints full details of a single customer record. */
void printCustomerSummary(const Customer *c, int queuePosition) {
    printf("\n------------------------------------------------\n");
    printf("  Customer Name   : %s\n", c->name);
    printf("  Token Number    : %s\n", c->token);
    printf("  Account Number  : %s\n", c->accountNumber);
    printf("  Service Category: %s\n", getServiceName(c->service));
    printf("  Priority Status : %s\n", getCustomerTypeName(c->type));
    printf("  Current Status  : %s\n", getStatusName(c->status));
    if (c->status == STATUS_WAITING) {
        printf("  Queue Position  : %d\n", queuePosition);
    } else if (c->status == STATUS_SERVING) {
        printf("  Assigned Counter: Counter %d\n", c->assignedCounter);
    } else if (c->status == STATUS_COMPLETED) {
        printf("  Served Counter  : Counter %d\n", c->assignedCounter);
        printf("  Completed At    : %s\n", c->completionTime);
    } else if (c->status == STATUS_CANCELLED) {
        printf("  Cancelled At    : %s\n", c->completionTime);
    }
    printf("  Registered At   : %s\n", c->registrationTime);
    printf("------------------------------------------------\n");
}

/* Displays a tabular overview of all registered customers. */
void viewAllCustomers(const Customer customers[], int count) {
    printf("\n==========================================================================================\n");
    printf("                                  ALL CUSTOMER RECORDS (%d)\n", count);
    printf("==========================================================================================\n");

    if (count == 0) {
        printf("  No customer records found.\n");
        printf("==========================================================================================\n");
        return;
    }

    printf("  %-7s %-18s %-14s %-16s %-9s %-10s %-7s\n",
           "Token", "Name", "Account No.", "Service", "Type", "Status", "Counter");
    printf("------------------------------------------------------------------------------------------\n");

    for (int i = 0; i < count; i++) {
        char counterStr[12];
        if (customers[i].assignedCounter > 0) {
            snprintf(counterStr, sizeof(counterStr), "C-%d", customers[i].assignedCounter);
        } else {
            snprintf(counterStr, sizeof(counterStr), "-");
        }

        printf("  %-7s %-18.18s %-14s %-16s %-9s %-10s %-7s\n",
               customers[i].token,
               customers[i].name,
               customers[i].accountNumber,
               getServiceName(customers[i].service),
               getCustomerTypeName(customers[i].type),
               getStatusName(customers[i].status),
               counterStr);
    }
    printf("==========================================================================================\n");
}
