# Bank Queue Management System Using Queue Data Structure in C

A complete, menu-driven console application built in **C (C11)** demonstrating the practical application of **Circular Array Queues**, **FIFO (First-In, First-Out)** scheduling, **Priority Queue** handling, **Structures**, **Arrays**, **Pointers**, **Functions**, and **File Handling**.

---

## 1. Project Introduction

In modern banking environments, managing customer flow efficiently is essential to minimize waiting time, ensure fair service order, and prioritize senior citizens or differently-abled customers. The **Bank Queue Management System** simulates a real-world bank token and counter management workflow using fundamental Data Structures in C.

Customers register at the reception desk, receive an auto-generated unique token (`B001`, `B002`, ...), wait in either the **Priority Queue** or **Normal Queue**, and are routed to **3 parallel bank counters** (`Counter 1`, `Counter 2`, `Counter 3`). All records and token counters are persisted to disk so the system resumes cleanly across restarts.

---

## 2. Project Objectives

- Implement **two Circular Array Queues** (Priority Queue and Normal Queue) from scratch in C.
- Enforce **FIFO order** within each queue category while giving **strict priority** to Priority customers over Normal customers.
- Manage **3 simultaneous bank counters** with availability tracking and service statistics.
- Provide complete **token lifecycle management**: Registration, Token Slip Generation, Calling, Completion, Searching, Waiting Position Estimation, and Cancellation.
- Persist customer records, completed transaction history, and token sequence settings using **Standard C File Handling** (`customers.dat`, `history.dat`, `settings.dat`).
- Maintain clean modular C code suitable for college mini-project evaluation and viva voce.

---

## 3. Project Features

- **Customer Registration & Input Validation**: Validates customer name, 6–18 digit account number, prevents duplicate active tokens for the same account, and assigns unique non-repeating tokens (`B001`, `B002`, ...).
- **Dual Circular Queues**: Separate `priorityQueue` and `normalQueue` with wrap-around indexing, overflow/underflow checks, and order-preserving mid-queue cancellation.
- **3 Bank Counters**: Tracks `Available` / `Busy` status, currently assigned customer, and number of customers served per counter.
- **Token Search & Waiting Position**: Search by Token Number or Account Number; check customers ahead and estimated waiting time (with clear note on parallel 3-counter execution).
- **Daily Report & Transaction History**: Real-time statistics computed directly from actual customer records, plus persistent history of all completed services.
- **Safe Persistence**: Atomic file updates using temporary files and `rename()` to prevent data corruption on exit or restart.

---

## 4. Technologies Used

- **Programming Language**: C (ISO C11 Standard)
- **Compiler**: GCC (MinGW 6.3.0 or newer)
- **Standard Libraries Only**: `<stdio.h>`, `<stdlib.h>`, `<string.h>`, `<ctype.h>`, `<time.h>`, `<direct.h>` (for `_mkdir` on Windows)
- **Platform**: Windows Console (PowerShell / Command Prompt)

---

## 5. Hardware Requirements

- **Processor**: Intel/AMD x86 or x64 processor (1 GHz or higher)
- **RAM**: Minimum 512 MB (uses < 2 MB at runtime)
- **Storage**: 10 MB free disk space for source, executable, and `.dat` files
- **Display**: Standard console/terminal window (80+ columns recommended)

---

## 6. Software Requirements

- **Operating System**: Windows 10 / 11 (or Linux/macOS with GCC)
- **Compiler**: MinGW GCC (`gcc.exe`) supporting `-std=c11`
- **Terminal**: Windows PowerShell or Command Prompt

---

## 7. Data Structures Used

1. **Circular Array Queue (`CircularQueue`)**: Fixed-size integer array (`MAX_QUEUE_CAPACITY = 50`) storing indices into the `customers[]` array, with `front`, `rear`, `size`, and `capacity`.
2. **Customer Record (`Customer` struct)**: Holds `token`, `name`, `accountNumber`, `service`, `type`, `status`, `assignedCounter`, `registrationTime`, and `completionTime`.
3. **Counter (`Counter` struct)**: Holds `counterId` (1–3), `isAvailable`, `currentCustomerIdx`, and `customersServed`.
4. **Service History (`ServiceHistory` struct)**: Holds completed transaction metadata stored in `data/history.dat`.
5. **Application Settings (`AppSettings` struct)**: Holds `nextTokenNumber` and `avgServiceTimeMinutes` stored in `data/settings.dat`.

---

## 8. Explanation of Circular Queue

In a simple linear array queue, repeated `dequeue()` operations leave unused empty slots at the beginning of the array, causing false overflow even when space is available.

A **Circular Queue** solves this by treating the array as a ring using the modulo operator (`%`):

- **Next Rear**: `rear = (rear + 1) % capacity`
- **Next Front**: `front = (front + 1) % capacity`
- **Empty Condition**: `size == 0`
- **Full Condition**: `size == capacity`

---

## 9. Explanation of Priority Queue

Our system implements a **Two-Level Priority Queue** using two separate circular FIFO queues:

1. **Priority Customer Queue** (Senior Citizens / Priority)
2. **Normal Customer Queue** (General Customers)

When a counter becomes free and `Call Next Customer` is triggered:
1. The system checks `!isEmpty(&priorityQueue)` first.
2. Only if `priorityQueue` is empty does it dequeue from `normalQueue`.
3. Within each queue, strict **FIFO** order is maintained.

---

## 10. Explanation of Enqueue and Dequeue

- **Enqueue**:
  1. Check `isFull(q)` (`size == capacity`). If full, return overflow (`0`).
  2. Compute `q->rear = (q->rear + 1) % q->capacity`.
  3. Store `q->items[q->rear] = customerIndex`.
  4. Increment `q->size`.
- **Dequeue**:
  1. Check `isEmpty(q)` (`size == 0`). If empty, return underflow (`0`).
  2. Read `*customerIndex = q->items[q->front]`.
  3. Compute `q->front = (q->front + 1) % q->capacity`.
  4. Decrement `q->size`. If `q->size == 0`, reset `front = 0` and `rear = -1`.

---

## 11. Explanation of File Handling

The system persists state across three files inside `data/`:

| File | Format | Purpose | C File Operations Used |
| :--- | :--- | :--- | :--- |
| `data/customers.dat` | Binary | Snapshot of all `Customer` records | `fopen`, `fseek`, `ftell`, `fread`, `fwrite`, `remove`, `rename`, `fclose` |
| `data/history.dat` | Binary | Append-only log of completed `ServiceHistory` records | `fopen`, `fseek`, `ftell`, `fread`, `fwrite`, `fclose` |
| `data/settings.dat` | Text | Stores `nextTokenNumber` and `avgServiceTimeMinutes` | `fopen`, `fprintf`, `fscanf`, `remove`, `rename`, `fclose` |

**Restart & Anti-Duplication Strategy**:
- On startup, `loadCustomers()` reads `customers.dat`, `rebuildQueuesFromCustomers()` re-enqueues all `STATUS_WAITING` customers in order, and `rebuildCountersFromCustomers()` restores `STATUS_SERVING` counters and `customersServed` counts.
- `syncNextTokenNumber()` ensures `nextTokenNumber` is always strictly greater than the highest saved token number, preventing duplicate tokens even if `settings.dat` is missing.
- `saveCustomers()` and `saveSettings()` write to a `.tmp` file first and atomically replace the target using `rename()`.

---

## 12. Project Folder Structure

```text
Bank_Queue_Management/
|-- main.c              # Main menu loop & user workflow handlers
|-- queue.h             # CircularQueue struct & operation prototypes
|-- queue.c             # CircularQueue Enqueue, Dequeue, Peek, Remove, Display
|-- customer.h          # Customer & ServiceHistory structs, enums, validation
|-- customer.c          # Input validation, lookup, token slip & table printing
|-- counter.h           # Counter struct & 3-counter management prototypes
|-- counter.c           # Call next customer, complete service, counter status
|-- file_handler.h      # File paths, AppSettings, persistence prototypes
|-- file_handler.c      # Binary & text file I/O with atomic rename()
|-- report.h            # Daily report & transaction history prototypes
|-- report.c            # Live report calculation & history viewer
|-- README.md           # Project documentation
|-- data/
    |-- customers.dat   # Saved customer records
    |-- history.dat     # Completed service history
    |-- settings.dat    # Next token number & average service time
```

---

## 13. Compilation Instructions (Windows PowerShell)

Navigate to the project directory and compile using GCC with C11 standard:

```powershell
cd "Bank_Queue_Management"
gcc -std=c11 -Wall -Wextra -o bank_queue.exe main.c queue.c customer.c counter.c file_handler.c report.c
```

---

## 14. Execution Instructions (Windows PowerShell)

Run the compiled executable:

```powershell
.\bank_queue.exe
```

---

## 15. Sample Input and Output

```text
================================================
              CUSTOMER REGISTRATION
================================================
Enter Customer Name: Rahul
Enter Account Number (6-18 digits): 123456789

Select Service:
1. Cash Deposit
2. Cash Withdrawal
3. Passbook Update
4. Account Enquiry
Enter Service Choice (1-4): 1

Select Customer Type:
1. Normal
2. Priority (Senior Citizen / Differently Abled)
Enter Customer Type (1-2): 1

Customer Registered Successfully!

Token Number  : B001
Queue Position: 1
Customer Type : Normal
================================================
```

---

## 16. Algorithms for Major Operations

### Algorithm 1: Customer Registration
1. Start.
2. Validate Customer Name (letters/spaces) and Account Number (6–18 digits, not already active).
3. Select Service Category (1–4) and Customer Type (1 = Normal, 2 = Priority).
4. Check if the target circular queue is full; if full, display overflow error and return.
5. Generate token `B<nextTokenNumber>` (zero-padded to 3 digits), set status to `Waiting`, and record timestamp.
6. Enqueue customer index into `priorityQueue` or `normalQueue`.
7. Increment `nextTokenNumber`, save `customers.dat` and `settings.dat`, and display token details.
8. Stop.

### Algorithm 2: Call Next Customer
1. Start.
2. Search `counters[0..2]` for an available counter (`isAvailable == 1`). If none, report all counters busy and return.
3. If `priorityQueue` is not empty, `dequeue(&priorityQueue, &custIdx)`.
4. Else if `normalQueue` is not empty, `dequeue(&normalQueue, &custIdx)`.
5. Else report both queues empty and return.
6. Mark counter busy (`isAvailable = 0`, `currentCustomerIdx = custIdx`), set customer `status = Serving`, `assignedCounter = counterId`.
7. Save `customers.dat` and display assignment.
8. Stop.

### Algorithm 3: Cancel Waiting Token
1. Start.
2. Read token number and search `customers[]`.
3. If not found, report error and return.
4. If status is `Serving`, `Completed`, or `Cancelled`, reject cancellation and return.
5. Call `removeFromQueue()` on the customer's queue to remove the index while preserving FIFO order.
6. Set status to `Cancelled`, record timestamp, and save `customers.dat`.
7. Stop.

---

## 17. Flowchart

```mermaid
flowchart TD
    A["Start Program"] --> B["Load settings.dat & customers.dat"]
    B --> C["Rebuild Queues & Counters"]
    C --> D["Display Main Menu (1-13)"]
    D --> E{"User Choice"}
    E -- "1: Register" --> F["Validate Input & Enqueue (Priority/Normal)"]
    E -- "3: Call Next" --> G{"Counter Available?"}
    G -- "No" --> H["Show All Counters Busy"]
    G -- "Yes" --> I{"Priority Queue Empty?"}
    I -- "No" --> J["Dequeue Priority Customer"]
    I -- "Yes" --> K["Dequeue Normal Customer"]
    J --> L["Assign to Counter & Save"]
    K --> L
    E -- "4: Complete" --> M["Mark Completed, Free Counter, Save history.dat"]
    E -- "8: Cancel" --> N["Verify Waiting & Remove from Queue"]
    E -- "11: Report" --> O["Compute Stats from Records"]
    E -- "13: Exit" --> P["Save Files & Exit"]
    F --> D
    H --> D
    L --> D
    M --> D
    N --> D
    O --> D
```

---

## 18. Data Structure Diagram

```text
Priority CircularQueue (capacity = 50)
+------+------+------+------+-----+------+
| idx3 | idx4 | idx5 |  --  | ... |  --  |
+------+------+------+------+-----+------+
   ^                    ^
 front=0              rear=2   (size = 3)

Normal CircularQueue (capacity = 50)
+------+------+------+------+-----+------+
|  --  | idx0 | idx2 |  --  | ... |  --  |
+------+------+------+------+-----+------+
          ^      ^
       front=1  rear=2         (size = 2, idx1 cancelled)

Counters[3]
+------------------+------------------+------------------+
| Counter 1        | Counter 2        | Counter 3        |
| Busy -> idx3     | Available        | Busy -> idx5     |
| Served: 0        | Served: 1        | Served: 0        |
+------------------+------------------+------------------+
```

---

## 19. Test Cases and Results

| ID | Test Case | Expected Result | Actual Result | Status |
| :--- | :--- | :--- | :--- | :--- |
| TC-01 | Register 1 normal customer | Token `B001`, Pos `1`, Normal | `B001`, Pos `1`, Normal | Pass |
| TC-02 | Register multiple normal customers | Sequential tokens `B002`, `B003` | `B002` (Pos 2), `B003` (Pos 3) | Pass |
| TC-03 | Register 1 priority customer | Token `B004`, Pos `1` in Priority | `B004`, Pos `1` | Pass |
| TC-04 | Register multiple priority customers | `B005` (Pos 2), `B006` (Pos 3) | `B005` (Pos 2), `B006` (Pos 3) | Pass |
| TC-05 | Call next customer | Priority `B004` assigned to Counter 1 | Counter 1 -> `B004` | Pass |
| TC-06 | Priority served before normal | `B004`, `B005`, `B006` called before `B001` | Priority served first | Pass |
| TC-07 | FIFO order within each category | `B004->B005->B006`; `B001->B003` | Strict FIFO preserved | Pass |
| TC-08 | Assign customers to 3 counters | Counter 1, 2, 3 become Busy | All 3 counters Busy | Pass |
| TC-09 | Call customer when all counters busy | Displays busy notice | `All 3 counters are currently busy` | Pass |
| TC-10 | Complete service at Counter 2 | `B005` marked Completed, written to `history.dat` | `B005` Completed | Pass |
| TC-11 | Counter becomes available after completion | Counter 2 shows Available, Served = 1 | Counter 2 Available, Served = 1 | Pass |
| TC-12 | Search valid token (`B001`) | Displays customer summary & position | Displayed `B001` details | Pass |
| TC-13 | Search invalid token (`B999`) | Displays not found message | `[Not Found]` displayed | Pass |
| TC-14 | Cancel waiting token (`B002`) | Status = Cancelled, removed from queue | `B002` cancelled, `B003` shifted | Pass |
| TC-15 | Cancel completed/serving token | Rejected with error message | Error shown for `B005` & `B004` | Pass |
| TC-16 | Check waiting position (`B003`) | Shows customers ahead and position | Position & ahead count shown | Pass |
| TC-17 | Check estimated waiting time | Shows estimate with 3-counter disclaimer | Displayed minutes + note | Pass |
| TC-18 | Call next on empty queues | Displays empty queue notice | `No customers waiting` shown | Pass |
| TC-19 | Register 51st customer in full queue | 50 succeed, 51st rejected with overflow | `Normal queue is currently full` | Pass |
| TC-20 | Exit and restart application | Program saves & exits cleanly | Exited with code 0 | Pass |
| TC-21 | Verify loaded records after restart | Queues, counters, report, history intact | All 6 records & history restored | Pass |
| TC-22 | Verify tokens do not repeat after restart | Next registered customer gets `B007` | Token `B007` assigned | Pass |

---

## 20. Advantages

- Fair and predictable **FIFO** service within each category.
- Dedicated **Priority Queue** ensures senior citizens and priority visitors are served promptly.
- **O(1)** time complexity for `enqueue`, `dequeue`, and `peek` operations.
- Zero external dependencies—runs natively on standard C11.
- Persistent storage protects against data loss across restarts.

---

## 21. Limitations

- Fixed queue capacity (`MAX_QUEUE_CAPACITY = 50`) and customer array (`MAX_CUSTOMERS = 500`).
- Console-based interface (single-terminal, non-networked).
- Waiting time is an approximation based on a fixed average service duration.

---

## 22. Future Improvements

- Dynamic memory allocation (`malloc`/`realloc`) for unlimited daily customer capacity.
- Starvation prevention (aging) so normal customers are guaranteed service after N consecutive priority calls.
- Role-based admin settings menu to update `avgServiceTimeMinutes` at runtime.
- Export daily reports to `.csv` for spreadsheet analysis.

---

## 23. Conclusion

The **Bank Queue Management System** successfully demonstrates how core Data Structures—specifically **Circular Array Queues** and **Priority Queues**—combine with **C Structures** and **File Handling** to solve a real-world service scheduling problem cleanly, reliably, and efficiently.

---

## 24. Viva Questions and Answers (22 Questions)

1. **What is a Queue?**  
   A linear data structure that follows the **FIFO (First-In, First-Out)** principle, where insertions happen at the `rear` and deletions happen at the `front`.
2. **Why did you use a Circular Queue instead of a simple linear array queue?**  
   In a linear array queue, dequeuing leaves empty slots at the front that cannot be reused. A circular queue wraps `rear` and `front` around using modulo (`% capacity`), reusing freed space in O(1) time.
3. **What is the formula for circular increment?**  
   `index = (index + 1) % capacity`.
4. **How do you detect Queue Overflow and Queue Underflow?**  
   Overflow occurs when `size == capacity` (`isFull()`). Underflow occurs when `size == 0` (`isEmpty()`).
5. **What is the time complexity of `enqueue()` and `dequeue()`?**  
   Both take **O(1)** constant time.
6. **How is the Priority Queue implemented in this project?**  
   Using two separate circular FIFO queues: `priorityQueue` and `normalQueue`. `callNextCustomer()` always checks `priorityQueue` first and only dequeues from `normalQueue` when `priorityQueue` is empty.
7. **Why do the queues store `int` indices instead of full `Customer` structs?**  
   Storing indices into `customers[]` avoids duplicating large structs in memory and ensures a single source of truth when a customer's status changes (e.g., Waiting -> Serving -> Completed).
8. **How does token cancellation preserve FIFO order?**  
   `removeFromQueue()` traverses the circular queue from `front` for `size` elements, copies all elements except the cancelled index into a temporary array, and resets `front = 0`, `rear = newSize - 1`.
9. **What is the purpose of `sizeof(Customer)` in `fread()` and `fwrite()`?**  
   It tells the C runtime the exact byte size of each struct record so binary reads/writes align with the struct layout.
10. **Why do you write to a `.tmp` file and use `rename()`?**  
    If the program crashes mid-write, the original `.dat` file remains intact. `rename()` atomically replaces the old file only after the new file is completely written and closed.
11. **How do you prevent duplicate token numbers after restarting the program?**  
    `settings.dat` stores `nextTokenNumber`, and `syncNextTokenNumber()` on startup also scans all loaded tokens in `customers.dat` to ensure `nextTokenNumber` is always greater than the highest existing token.
12. **What happens if `data/customers.dat` does not exist on the first run?**  
    `fopen(..., "rb")` returns `NULL`, which `loadCustomers()` handles safely by setting `*count = 0` and returning success.
13. **Why did you use `fgets()` instead of `gets()` or `scanf("%s")`?**  
    `gets()` is unsafe and removed in C11 because it causes buffer overflows. `fgets()` bounds input to the buffer size, and `readSafeLine()` also flushes any leftover characters from `stdin`.
14. **How are `Waiting` customers restored after a restart?**  
    `rebuildQueuesFromCustomers()` iterates through `customers[]` in registration order and re-enqueues every customer whose status is `STATUS_WAITING` into the appropriate queue.
15. **How are `Busy` counters restored after a restart?**  
    `rebuildCountersFromCustomers()` scans `customers[]` for `STATUS_SERVING` and assigns those customers back to their `assignedCounter` (1–3).
16. **Why can't a `Serving` or `Completed` customer be cancelled?**  
    Because they are no longer in the waiting queue—cancelling them would corrupt active counter assignments or completed financial records.
17. **What is the difference between `fprintf`/`fscanf` and `fwrite`/`fread`?**  
    `fprintf`/`fscanf` perform formatted text I/O (human-readable, used for `settings.dat`), whereas `fwrite`/`fread` perform raw binary I/O (faster and exact struct layout, used for `customers.dat` and `history.dat`).
18. **Why is `fseek()` used in `loadCustomers()`?**  
    `fseek(fp, 0, SEEK_END)` followed by `ftell(fp)` determines the file size in bytes so we know how many `Customer` records exist before calling `fread()`.
19. **How is the estimated waiting time calculated?**  
    `customersAhead * avgServiceTimeMinutes`, where `customersAhead` includes all waiting Priority customers if the caller is a Normal customer.
20. **Why does the waiting time display a disclaimer?**  
    Because 3 counters operate simultaneously, so actual waiting time may be shorter than a single-counter linear estimate.
21. **What C standard is used to compile this project?**  
    ISO C11 (`gcc -std=c11 -Wall -Wextra`).
22. **What is the benefit of splitting the code into `.h` and `.c` files?**  
    Modularity, separation of concerns (Queue, Customer, Counter, File I/O, Report), easier debugging, and cleaner team/viva presentation.
