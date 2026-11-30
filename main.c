#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "customer.h"
#include "queue.h"
#include "counter.h"
#include "file_handler.h"
#include "report.h"

/*
 * Ensures settings.nextTokenNumber is strictly greater than any existing
 * token in customers[] so tokens never duplicate after a restart.
 */
static void syncNextTokenNumber(const Customer customers[], int count, AppSettings *settings) {
    int maxNum = 0;
    for (int i = 0; i < count; i++) {
        int num = 0;
        if (sscanf(customers[i].token, "B%d", &num) == 1) {
            if (num > maxNum) {
                maxNum = num;
            }
        }
    }
    if (settings->nextTokenNumber <= maxNum) {
        settings->nextTokenNumber = maxNum + 1;
        saveSettings(settings);
    }
}

/* Menu Option 1: Register a new customer and assign a unique token. */
static void handleRegisterCustomer(Customer customers[], int *customerCount,
                                   CircularQueue *priorityQueue, CircularQueue *normalQueue,
                                   AppSettings *settings) {
    printf("\n================================================\n");
    printf("              CUSTOMER REGISTRATION\n");
    printf("================================================\n");

    if (*customerCount >= MAX_CUSTOMERS) {
        printf("\n  [Error] Maximum customer storage limit (%d) reached.\n", MAX_CUSTOMERS);
        return;
    }

    Customer newCust;
    memset(&newCust, 0, sizeof(Customer));

    /* 1. Customer Name */
    while (1) {
        printf("Enter Customer Name: ");
        readSafeLine(newCust.name, sizeof(newCust.name));
        if (isValidName(newCust.name)) {
            break;
        }
        printf("  [Error] Invalid name. Use letters, spaces, dots, or hyphens only.\n");
    }

    /* 2. Account Number */
    while (1) {
        printf("Enter Account Number (6-18 digits): ");
        readSafeLine(newCust.accountNumber, sizeof(newCust.accountNumber));
        if (!isValidAccountNumber(newCust.accountNumber)) {
            printf("  [Error] Account number must contain 6 to 18 digits only.\n");
            continue;
        }
        if (isAccountCurrentlyActive(customers, *customerCount, newCust.accountNumber)) {
            printf("  [Error] This account already has an active Waiting/Serving token.\n");
            return;
        }
        break;
    }

    /* 3. Service Category */
    printf("\nSelect Service:\n");
    printf("1. Cash Deposit\n");
    printf("2. Cash Withdrawal\n");
    printf("3. Passbook Update\n");
    printf("4. Account Enquiry\n");
    newCust.service = (ServiceCategory)readIntInRange("Enter Service Choice (1-4): ", 1, 4);

    /* 4. Customer Type */
    printf("\nSelect Customer Type:\n");
    printf("1. Normal\n");
    printf("2. Priority (Senior Citizen / Differently Abled)\n");
    newCust.type = (CustomerType)readIntInRange("Enter Customer Type (1-2): ", 1, 2);

    /* Check queue capacity before assigning token */
    CircularQueue *targetQueue = (newCust.type == TYPE_PRIORITY) ? priorityQueue : normalQueue;
    if (isFull(targetQueue)) {
        printf("\n  [Error] %s queue is currently full (Capacity: %d). Please wait.\n",
               getCustomerTypeName(newCust.type), MAX_QUEUE_CAPACITY);
        return;
    }

    /* Generate unique token (B001, B002, ...) */
    snprintf(newCust.token, sizeof(newCust.token), "B%03d", settings->nextTokenNumber);
    newCust.status = STATUS_WAITING;
    newCust.assignedCounter = 0;
    getCurrentTimestamp(newCust.registrationTime, sizeof(newCust.registrationTime));
    snprintf(newCust.completionTime, sizeof(newCust.completionTime), "-");

    int newIdx = *customerCount;
    customers[newIdx] = newCust;
    (*customerCount)++;

    enqueue(targetQueue, newIdx);
    int position = getQueuePosition(targetQueue, newIdx);

    settings->nextTokenNumber++;
    saveCustomers(customers, *customerCount);
    saveSettings(settings);

    printf("\nCustomer Registered Successfully!\n\n");
    printf("Token Number  : %s\n", newCust.token);
    printf("Queue Position: %d\n", position);
    printf("Customer Type : %s\n", getCustomerTypeName(newCust.type));
    printf("================================================\n");
}

/* Menu Option 2: Generate / Reprint a customer's formatted Token Slip. */
static void handleGenerateTokenSlip(const Customer customers[], int customerCount,
                                    const CircularQueue *priorityQueue,
                                    const CircularQueue *normalQueue) {
    printf("\n================================================\n");
    printf("            GENERATE / VIEW TOKEN SLIP\n");
    printf("================================================\n");

    if (customerCount == 0) {
        printf("  No customers registered yet. Please register a customer first.\n");
        return;
    }

    printf("Find customer by:\n");
    printf("1. Token Number\n");
    printf("2. Account Number\n");
    int choice = readIntInRange("Enter Choice (1-2): ", 1, 2);

    int idx = -1;
    char input[32];
    if (choice == 1) {
        printf("Enter Token Number (e.g., B001): ");
        readSafeLine(input, sizeof(input));
        idx = findCustomerByToken(customers, customerCount, input);
    } else {
        printf("Enter Account Number: ");
        readSafeLine(input, sizeof(input));
        idx = findCustomerByAccount(customers, customerCount, input);
    }

    if (idx == -1) {
        printf("\n  [Not Found] No matching customer record found.\n");
        return;
    }

    const CircularQueue *q = (customers[idx].type == TYPE_PRIORITY) ? priorityQueue : normalQueue;
    int pos = (customers[idx].status == STATUS_WAITING) ? getQueuePosition(q, idx) : 0;
    printTokenSlip(&customers[idx], pos);
}

/* Menu Option 3: Call next eligible customer to an available counter. */
static void handleCallNextCustomer(Counter counters[], CircularQueue *priorityQueue,
                                     CircularQueue *normalQueue, Customer customers[],
                                     int customerCount) {
    printf("\n================================================\n");
    printf("               CALL NEXT CUSTOMER\n");
    printf("================================================\n");

    int counterId = 0;
    int custIdx = -1;
    int result = callNextCustomer(counters, priorityQueue, normalQueue, customers,
                                  &counterId, &custIdx);

    if (result == -1) {
        printf("  [Notice] All 3 counters are currently busy. Complete a service first.\n");
        return;
    }
    if (result == 0) {
        printf("  [Notice] No customers waiting in Priority or Normal queues.\n");
        return;
    }

    saveCustomers(customers, customerCount);

    printf("  Next Customer Assigned!\n");
    printf("  Counter Number : Counter %d\n", counterId);
    printf("  Token Number   : %s\n", customers[custIdx].token);
    printf("  Customer Name  : %s\n", customers[custIdx].name);
    printf("  Customer Type  : %s\n", getCustomerTypeName(customers[custIdx].type));
    printf("  Service        : %s\n", getServiceName(customers[custIdx].service));
    printf("================================================\n");
}

/* Menu Option 4: Complete service at a busy counter and save history. */
static void handleCompleteService(Counter counters[], Customer customers[], int customerCount) {
    printf("\n================================================\n");
    printf("            COMPLETE CUSTOMER SERVICE\n");
    printf("================================================\n");

    if (!hasBusyCounter(counters)) {
        printf("  [Notice] All counters are currently available. No active service to complete.\n");
        return;
    }

    displayCounters(counters, customers);
    int counterId = readIntInRange("Enter Counter ID to complete service (1-3): ", 1, NUM_COUNTERS);

    ServiceHistory history;
    if (!completeCustomerService(counters, customers, counterId, &history)) {
        printf("\n  [Error] Counter %d is currently available (not serving any customer).\n", counterId);
        return;
    }

    saveCustomers(customers, customerCount);
    appendHistoryRecord(&history);

    printf("\n  [Success] Service completed at Counter %d!\n", counterId);
    printf("  Token %s (%s) marked as Completed.\n", history.token, history.name);
    printf("  Counter %d is now Available.\n", counterId);
}

/* Menu Option 5: Display both Priority and Normal waiting queues. */
static void handleDisplayQueues(const CircularQueue *priorityQueue,
                                const CircularQueue *normalQueue,
                                const Customer customers[]) {
    printf("\n================================================================================\n");
    printf("                            WAITING QUEUES OVERVIEW\n");
    printf("================================================================================\n");
    displayQueue(priorityQueue, customers, "PRIORITY CUSTOMER QUEUE (Senior Citizen / Priority)");
    displayQueue(normalQueue, customers, "NORMAL CUSTOMER QUEUE");
}

/* Menu Option 7: Search customer by Token Number or Account Number. */
static void handleSearchCustomer(const Customer customers[], int customerCount,
                                 const CircularQueue *priorityQueue,
                                 const CircularQueue *normalQueue) {
    printf("\n================================================\n");
    printf("                SEARCH CUSTOMER\n");
    printf("================================================\n");

    if (customerCount == 0) {
        printf("  No customer records available.\n");
        return;
    }

    printf("Search by:\n");
    printf("1. Token Number\n");
    printf("2. Account Number\n");
    int choice = readIntInRange("Enter Choice (1-2): ", 1, 2);

    char query[32];
    int idx = -1;

    if (choice == 1) {
        printf("Enter Token Number (e.g., B001): ");
        readSafeLine(query, sizeof(query));
        idx = findCustomerByToken(customers, customerCount, query);
    } else {
        printf("Enter Account Number: ");
        readSafeLine(query, sizeof(query));
        idx = findCustomerByAccount(customers, customerCount, query);
    }

    if (idx == -1) {
        printf("\n  [Not Found] No customer found matching '%s'.\n", query);
        return;
    }

    const CircularQueue *q = (customers[idx].type == TYPE_PRIORITY) ? priorityQueue : normalQueue;
    int pos = (customers[idx].status == STATUS_WAITING) ? getQueuePosition(q, idx) : 0;
    printCustomerSummary(&customers[idx], pos);
}

/* Menu Option 8: Cancel a waiting customer's token. */
static void handleCancelToken(Customer customers[], int customerCount,
                              CircularQueue *priorityQueue, CircularQueue *normalQueue) {
    printf("\n================================================\n");
    printf("             CANCEL CUSTOMER TOKEN\n");
    printf("================================================\n");

    char token[MAX_TOKEN_LEN];
    printf("Enter Token Number to cancel (e.g., B001): ");
    readSafeLine(token, sizeof(token));

    int idx = findCustomerByToken(customers, customerCount, token);
    if (idx == -1) {
        printf("\n  [Error] Token '%s' does not exist.\n", token);
        return;
    }

    if (customers[idx].status == STATUS_SERVING) {
        printf("\n  [Error] Cannot cancel token %s. Customer is currently being served at Counter %d.\n",
               customers[idx].token, customers[idx].assignedCounter);
        return;
    }
    if (customers[idx].status == STATUS_COMPLETED) {
        printf("\n  [Error] Cannot cancel token %s. Service is already completed.\n",
               customers[idx].token);
        return;
    }
    if (customers[idx].status == STATUS_CANCELLED) {
        printf("\n  [Error] Token %s is already cancelled.\n", customers[idx].token);
        return;
    }

    CircularQueue *q = (customers[idx].type == TYPE_PRIORITY) ? priorityQueue : normalQueue;
    if (!removeFromQueue(q, idx)) {
        printf("\n  [Error] Could not remove token %s from the waiting queue.\n", customers[idx].token);
        return;
    }

    customers[idx].status = STATUS_CANCELLED;
    getCurrentTimestamp(customers[idx].completionTime, sizeof(customers[idx].completionTime));
    saveCustomers(customers, customerCount);

    printf("\n  [Success] Token %s (%s) has been cancelled.\n",
           customers[idx].token, customers[idx].name);
}

/* Menu Option 9: Check waiting position and estimated waiting time. */
static void handleCheckWaitingPosition(const Customer customers[], int customerCount,
                                       const CircularQueue *priorityQueue,
                                       const CircularQueue *normalQueue,
                                       const AppSettings *settings) {
    printf("\n================================================\n");
    printf("            CHECK WAITING POSITION\n");
    printf("================================================\n");

    char token[MAX_TOKEN_LEN];
    printf("Enter Token Number (e.g., B001): ");
    readSafeLine(token, sizeof(token));

    int idx = findCustomerByToken(customers, customerCount, token);
    if (idx == -1) {
        printf("\n  [Not Found] Token '%s' not found.\n", token);
        return;
    }

    const Customer *c = &customers[idx];
    if (c->status != STATUS_WAITING) {
        printf("\n  Token %s (%s) is not waiting.\n", c->token, c->name);
        printf("  Current Status: %s\n", getStatusName(c->status));
        if (c->status == STATUS_SERVING) {
            printf("  Currently being served at Counter %d.\n", c->assignedCounter);
        }
        return;
    }

    const CircularQueue *q = (c->type == TYPE_PRIORITY) ? priorityQueue : normalQueue;
    int pos = getQueuePosition(q, idx);
    int customersAhead = (c->type == TYPE_PRIORITY) ? (pos - 1) : (priorityQueue->size + pos - 1);
    int estWaitMinutes = customersAhead * settings->avgServiceTimeMinutes;

    printf("\n------------------------------------------------\n");
    printf("  Token Number         : %s\n", c->token);
    printf("  Customer Name        : %s\n", c->name);
    printf("  Queue Category       : %s\n", getCustomerTypeName(c->type));
    printf("  Current Queue Pos.   : %d\n", pos);
    printf("  Customers Ahead      : %d\n", customersAhead);
    printf("  Avg Service Duration : %d min/customer\n", settings->avgServiceTimeMinutes);
    printf("  Approx. Waiting Time : %d minutes\n", estWaitMinutes);
    printf("------------------------------------------------\n");
    printf("  Note: Waiting time is only an estimate because\n");
    printf("  all 3 bank counters can work simultaneously.\n");
    printf("------------------------------------------------\n");
}

/* Menu Option 10: View all customer details or a specific customer. */
static void handleViewCustomerDetails(const Customer customers[], int customerCount) {
    viewAllCustomers(customers, customerCount);
}

static void printMainMenu(void) {
    printf("\n================================================\n");
    printf("          BANK QUEUE MANAGEMENT SYSTEM\n");
    printf("================================================\n\n");
    printf("                 MAIN MENU\n\n");
    printf("1. Register New Customer\n");
    printf("2. Generate Customer Token\n");
    printf("3. Call Next Customer\n");
    printf("4. Complete Customer Service\n");
    printf("5. Display Waiting Queue\n");
    printf("6. View Active Counters\n");
    printf("7. Search Customer\n");
    printf("8. Cancel Customer Token\n");
    printf("9. Check Waiting Position\n");
    printf("10. View Customer Details\n");
    printf("11. View Daily Report\n");
    printf("12. View Transaction History\n");
    printf("13. Exit\n\n");
    printf("================================================\n\n");
}

int main(void) {
    Customer customers[MAX_CUSTOMERS];
    int customerCount = 0;
    CircularQueue priorityQueue;
    CircularQueue normalQueue;
    Counter counters[NUM_COUNTERS];
    AppSettings settings;

    /* Load saved state from data/ files on startup */
    loadSettings(&settings);
    loadCustomers(customers, MAX_CUSTOMERS, &customerCount);
    syncNextTokenNumber(customers, customerCount, &settings);
    rebuildQueuesFromCustomers(customers, customerCount, &priorityQueue, &normalQueue);
    rebuildCountersFromCustomers(counters, customers, customerCount);

    int choice = 0;
    while (1) {
        printMainMenu();
        choice = readIntInRange("Enter Your Choice: ", 1, 13);

        switch (choice) {
            case 1:
                clearScreen();
                handleRegisterCustomer(customers, &customerCount,
                                       &priorityQueue, &normalQueue, &settings);
                pauseScreen();
                break;
            case 2:
                clearScreen();
                handleGenerateTokenSlip(customers, customerCount,
                                        &priorityQueue, &normalQueue);
                pauseScreen();
                break;
            case 3:
                clearScreen();
                handleCallNextCustomer(counters, &priorityQueue, &normalQueue,
                                       customers, customerCount);
                pauseScreen();
                break;
            case 4:
                clearScreen();
                handleCompleteService(counters, customers, customerCount);
                pauseScreen();
                break;
            case 5:
                clearScreen();
                handleDisplayQueues(&priorityQueue, &normalQueue, customers);
                pauseScreen();
                break;
            case 6:
                clearScreen();
                displayCounters(counters, customers);
                pauseScreen();
                break;
            case 7:
                clearScreen();
                handleSearchCustomer(customers, customerCount,
                                     &priorityQueue, &normalQueue);
                pauseScreen();
                break;
            case 8:
                clearScreen();
                handleCancelToken(customers, customerCount,
                                  &priorityQueue, &normalQueue);
                pauseScreen();
                break;
            case 9:
                clearScreen();
                handleCheckWaitingPosition(customers, customerCount,
                                           &priorityQueue, &normalQueue, &settings);
                pauseScreen();
                break;
            case 10:
                clearScreen();
                handleViewCustomerDetails(customers, customerCount);
                pauseScreen();
                break;
            case 11:
                clearScreen();
                displayDailyReport(customers, customerCount, counters);
                pauseScreen();
                break;
            case 12:
                clearScreen();
                displayTransactionHistory();
                pauseScreen();
                break;
            case 13:
                saveCustomers(customers, customerCount);
                saveSettings(&settings);
                printf("\n  All records saved safely. Thank you for using Bank Queue Management System!\n");
                return 0;
            default:
                printf("\n  [Error] Invalid choice.\n");
                break;
        }
    }

    return 0;
}
