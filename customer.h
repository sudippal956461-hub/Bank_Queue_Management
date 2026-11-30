#ifndef CUSTOMER_H
#define CUSTOMER_H

#define MAX_CUSTOMERS 500
#define MAX_NAME_LEN 64
#define MAX_ACCOUNT_LEN 20
#define MAX_TOKEN_LEN 10
#define MAX_TIME_LEN 24

/* Banking service categories offered at the counters */
typedef enum {
    SERVICE_CASH_DEPOSIT = 1,
    SERVICE_CASH_WITHDRAWAL = 2,
    SERVICE_PASSBOOK_UPDATE = 3,
    SERVICE_ACCOUNT_ENQUIRY = 4
} ServiceCategory;

/* Customer priority classification */
typedef enum {
    TYPE_NORMAL = 1,
    TYPE_PRIORITY = 2
} CustomerType;

/* Lifecycle states of a customer token */
typedef enum {
    STATUS_WAITING = 1,
    STATUS_SERVING = 2,
    STATUS_COMPLETED = 3,
    STATUS_CANCELLED = 4
} CustomerStatus;

/* Stores complete information for a single registered customer */
typedef struct {
    char token[MAX_TOKEN_LEN];
    char name[MAX_NAME_LEN];
    char accountNumber[MAX_ACCOUNT_LEN];
    ServiceCategory service;
    CustomerType type;
    CustomerStatus status;
    int assignedCounter; /* 0 when not assigned, 1..3 when serving/completed */
    char registrationTime[MAX_TIME_LEN];
    char completionTime[MAX_TIME_LEN];
} Customer;

/* Stores completed service details for transaction history */
typedef struct {
    char token[MAX_TOKEN_LEN];
    char name[MAX_NAME_LEN];
    char accountNumber[MAX_ACCOUNT_LEN];
    ServiceCategory service;
    CustomerType type;
    int counterId;
    char registrationTime[MAX_TIME_LEN];
    char completionTime[MAX_TIME_LEN];
} ServiceHistory;

/* String conversion helpers */
const char *getServiceName(ServiceCategory service);
const char *getCustomerTypeName(CustomerType type);
const char *getStatusName(CustomerStatus status);

/* Timestamp and validation helpers */
void getCurrentTimestamp(char *buffer, int bufferSize);
int isValidName(const char *name);
int isValidAccountNumber(const char *accountNumber);
void toUpperCaseStr(char *str);

/* Safe console input helpers */
void readSafeLine(char *buffer, int size);
int readIntInRange(const char *prompt, int minVal, int maxVal);
void clearScreen(void);
void pauseScreen(void);

/* Customer lookup and display helpers */
int findCustomerByToken(const Customer customers[], int count, const char *token);
int findCustomerByAccount(const Customer customers[], int count, const char *accountNumber);
int isAccountCurrentlyActive(const Customer customers[], int count, const char *accountNumber);
void printTokenSlip(const Customer *c, int queuePosition);
void printCustomerSummary(const Customer *c, int queuePosition);
void viewAllCustomers(const Customer customers[], int count);

#endif /* CUSTOMER_H */
