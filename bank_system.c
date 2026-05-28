#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ==========================================
// 1. DATA STRUCTURES (Pure C)
// ==========================================

struct Account {
    int accountId;
    char ownerName[100];
    int balance; // stored in cents (allows Radix Sort on integers)
};

struct AccountList {
    struct Account* data;
    int size;
    int capacity;
};

struct Transaction {
    int transactionId;
    int sourceAccountId;      // -1 for Deposit, external
    int destinationAccountId; // -1 for Withdrawal, external
    int amount;               // absolute transaction amount in cents (non-negative)
    char type[20];            // "DEPOSIT", "WITHDRAWAL", "TRANSFER"
    char timestamp[30];
};

struct TransactionList {
    struct Transaction* data;
    int size;
    int capacity;
};

// ==========================================
// 2. MEMORY MANAGEMENT UTILITIES
// ==========================================

void initAccountList(struct AccountList* list) {
    list->size = 0;
    list->capacity = 4;
    list->data = (struct Account*)malloc(list->capacity * sizeof(struct Account));
}

void addAccount(struct AccountList* list, struct Account acc) {
    if (list->size >= list->capacity) {
        list->capacity *= 2;
        list->data = (struct Account*)realloc(list->data, list->capacity * sizeof(struct Account));
    }
    list->data[list->size++] = acc;
}

void freeAccountList(struct AccountList* list) {
    free(list->data);
    list->data = NULL;
    list->size = 0;
    list->capacity = 0;
}

void initTransactionList(struct TransactionList* list) {
    list->size = 0;
    list->capacity = 4;
    list->data = (struct Transaction*)malloc(list->capacity * sizeof(struct Transaction));
}

void addTransaction(struct TransactionList* list, struct Transaction tx) {
    if (list->size >= list->capacity) {
        list->capacity *= 2;
        list->data = (struct Transaction*)realloc(list->data, list->capacity * sizeof(struct Transaction));
    }
    list->data[list->size++] = tx;
}

void freeTransactionList(struct TransactionList* list) {
    free(list->data);
    list->data = NULL;
    list->size = 0;
    list->capacity = 0;
}

// ==========================================
// 3. UTILITY FUNCTIONS
// ==========================================

void getTimestamp(char* buffer, int maxLen) {
    time_t rawtime;
    struct tm* timeinfo;
    time(&rawtime);
    timeinfo = localtime(&rawtime);
    if (timeinfo) {
        strftime(buffer, maxLen, "%Y-%m-%d %H:%M:%S", timeinfo);
    } else {
        strncpy(buffer, "2026-05-28 23:45:00", maxLen);
    }
}

// Format cents to dollars style string e.g. 1050 cents -> "$10.50"
void formatCurrency(int cents, char* buffer) {
    int dollars = cents / 100;
    int remainingCents = cents % 100;
    if (remainingCents < 0) remainingCents = -remainingCents;
    sprintf(buffer, "$%d.%02d", dollars, remainingCents);
}

// Clear the terminal stdin buffer safely
void clearInputBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

// ==========================================
// 4. RADIX SORT ALGORITHMS
// ==========================================

// Stable Counting Sort helper to sort Accounts by Balance based on specific digit
void countSortAccounts(struct Account* arr, int n, int exp) {
    struct Account* output = (struct Account*)malloc(n * sizeof(struct Account));
    int count[10] = {0};

    // Store count of occurrences of digit (arr[i].balance / exp) % 10
    for (int i = 0; i < n; i++) {
        int digit = (arr[i].balance / exp) % 10;
        count[digit]++;
    }

    // Adjust count[i] to represent position
    for (int i = 1; i < 10; i++) {
        count[i] += count[i - 1];
    }

    // Build the output array backwards to maintain stability
    for (int i = n - 1; i >= 0; i--) {
        int digit = (arr[i].balance / exp) % 10;
        output[count[digit] - 1] = arr[i];
        count[digit]--;
    }

    // Copy back to source array
    for (int i = 0; i < n; i++) {
        arr[i] = output[i];
    }

    free(output);
}

// Least Significant Digit (LSD) Radix Sort for Accounts by Balance (ascending)
void radixSortAccounts(struct Account* arr, int n) {
    if (n <= 1) return;

    // Find maximum balance
    int maxBalance = arr[0].balance;
    for (int i = 1; i < n; i++) {
        if (arr[i].balance > maxBalance) {
            maxBalance = arr[i].balance;
        }
    }

    // Do counting sort for every digit position
    for (int exp = 1; maxBalance / exp > 0; exp *= 10) {
        countSortAccounts(arr, n, exp);
    }
}

// Stable Counting Sort helper to sort Transactions by Amount based on specific digit
void countSortTransactions(struct Transaction* arr, int n, int exp) {
    struct Transaction* output = (struct Transaction*)malloc(n * sizeof(struct Transaction));
    int count[10] = {0};

    for (int i = 0; i < n; i++) {
        int digit = (arr[i].amount / exp) % 10;
        count[digit]++;
    }

    for (int i = 1; i < 10; i++) {
        count[i] += count[i - 1];
    }

    for (int i = n - 1; i >= 0; i--) {
        int digit = (arr[i].amount / exp) % 10;
        output[count[digit] - 1] = arr[i];
        count[digit]--;
    }

    for (int i = 0; i < n; i++) {
        arr[i] = output[i];
    }

    free(output);
}

// Least Significant Digit (LSD) Radix Sort for Transactions by Amount (ascending)
void radixSortTransactions(struct Transaction* arr, int n) {
    if (n <= 1) return;

    int maxAmount = arr[0].amount;
    for (int i = 1; i < n; i++) {
        if (arr[i].amount > maxAmount) {
            maxAmount = arr[i].amount;
        }
    }

    for (int exp = 1; maxAmount / exp > 0; exp *= 10) {
        countSortTransactions(arr, n, exp);
    }
}

// Helper to reverse Account arrays (for Descending standings)
void reverseAccounts(struct Account* arr, int n) {
    int start = 0;
    int end = n - 1;
    while (start < end) {
        struct Account temp = arr[start];
        arr[start] = arr[end];
        arr[end] = temp;
        start++;
        end--;
    }
}

// Helper to reverse Transaction arrays (for Descending standings)
void reverseTransactions(struct Transaction* arr, int n) {
    int start = 0;
    int end = n - 1;
    while (start < end) {
        struct Transaction temp = arr[start];
        arr[start] = arr[end];
        arr[end] = temp;
        start++;
        end--;
    }
}

// ==========================================
// 5. BANK SIMULATOR CORE LOGIC
// ==========================================

struct Account* findAccount(struct AccountList* list, int id) {
    for (int i = 0; i < list->size; ++i) {
        if (list->data[i].accountId == id) {
            return &list->data[i];
        }
    }
    return NULL;
}

int createAccount(struct AccountList* accountList, int id, const char* name, int initialDepositCents) {
    if (findAccount(accountList, id) != NULL) {
        printf("[ERROR] Account ID %d already exists.\n", id);
        return 0;
    }
    if (initialDepositCents < 0) {
        printf("[ERROR] Initial deposit cannot be negative.\n");
        return 0;
    }

    struct Account acc;
    acc.accountId = id;
    strncpy(acc.ownerName, name, sizeof(acc.ownerName) - 1);
    acc.ownerName[sizeof(acc.ownerName) - 1] = '\0';
    acc.balance = initialDepositCents;

    addAccount(accountList, acc);
    
    char cur[30];
    formatCurrency(initialDepositCents, cur);
    printf("[SUCCESS] Account created for %s (ID: %d) with initial balance of %s.\n", name, id, cur);
    return 1;
}

int performDeposit(struct AccountList* accountList, struct TransactionList* txList, int accountId, int amountCents, int* nextTxId) {
    struct Account* acc = findAccount(accountList, accountId);
    if (acc == NULL) {
        printf("[ERROR] Account ID %d not found.\n", accountId);
        return 0;
    }
    if (amountCents <= 0) {
        printf("[ERROR] Deposit amount must be positive.\n");
        return 0;
    }

    acc->balance += amountCents;

    struct Transaction tx;
    tx.transactionId = (*nextTxId)++;
    tx.sourceAccountId = -1; // External deposit
    tx.destinationAccountId = accountId;
    tx.amount = amountCents;
    strcpy(tx.type, "DEPOSIT");
    getTimestamp(tx.timestamp, sizeof(tx.timestamp));

    addTransaction(txList, tx);
    
    char cur[30];
    formatCurrency(amountCents, cur);
    char bal[30];
    formatCurrency(acc->balance, bal);
    printf("[SUCCESS] Deposited %s to Account ID: %d. New Balance: %s.\n", cur, accountId, bal);
    return 1;
}

int performWithdrawal(struct AccountList* accountList, struct TransactionList* txList, int accountId, int amountCents, int* nextTxId) {
    struct Account* acc = findAccount(accountList, accountId);
    if (acc == NULL) {
        printf("[ERROR] Account ID %d not found.\n", accountId);
        return 0;
    }
    if (amountCents <= 0) {
        printf("[ERROR] Withdrawal amount must be positive.\n");
        return 0;
    }
    if (acc->balance < amountCents) {
        printf("[ERROR] Insufficient funds in Account %d. Transaction declined.\n", accountId);
        return 0;
    }

    acc->balance -= amountCents;

    struct Transaction tx;
    tx.transactionId = (*nextTxId)++;
    tx.sourceAccountId = accountId;
    tx.destinationAccountId = -1; // External withdrawal
    tx.amount = amountCents;
    strcpy(tx.type, "WITHDRAWAL");
    getTimestamp(tx.timestamp, sizeof(tx.timestamp));

    addTransaction(txList, tx);
    
    char cur[30];
    formatCurrency(amountCents, cur);
    char bal[30];
    formatCurrency(acc->balance, bal);
    printf("[SUCCESS] Withdrew %s from Account ID: %d. New Balance: %s.\n", cur, accountId, bal);
    return 1;
}

int performTransfer(struct AccountList* accountList, struct TransactionList* txList, int srcId, int destId, int amountCents, int* nextTxId) {
    if (srcId == destId) {
        printf("[ERROR] Sender and receiver accounts cannot be identical.\n");
        return 0;
    }
    struct Account* src = findAccount(accountList, srcId);
    struct Account* dest = findAccount(accountList, destId);

    if (src == NULL) {
        printf("[ERROR] Source Account %d not found.\n", srcId);
        return 0;
    }
    if (dest == NULL) {
        printf("[ERROR] Destination Account %d not found.\n", destId);
        return 0;
    }
    if (amountCents <= 0) {
        printf("[ERROR] Transfer amount must be positive.\n");
        return 0;
    }
    if (src->balance < amountCents) {
        printf("[ERROR] Insufficient funds in Source Account %d. Transfer failed.\n", srcId);
        return 0;
    }

    src->balance -= amountCents;
    dest->balance += amountCents;

    struct Transaction tx;
    tx.transactionId = (*nextTxId)++;
    tx.sourceAccountId = srcId;
    tx.destinationAccountId = destId;
    tx.amount = amountCents;
    strcpy(tx.type, "TRANSFER");
    getTimestamp(tx.timestamp, sizeof(tx.timestamp));

    addTransaction(txList, tx);
    
    char cur[30];
    formatCurrency(amountCents, cur);
    printf("[SUCCESS] Transferred %s from Account %d to Account %d.\n", cur, srcId, destId);
    return 1;
}

// ==========================================
// 6. PRE-POPULATED SIMULATION BUILDER
// ==========================================

void runMockSimulation(struct AccountList* accList, struct TransactionList* txList, int* nextTxId) {
    printf("\n--- PRE-POPULATING BANK LEDGER SIMULATION ---\n");
    
    // Baseline deposits
    createAccount(accList, 1001, "Alice Smith", 500000);   // $5000.00
    createAccount(accList, 1002, "Bob Miller", 120000);    // $1200.00
    createAccount(accList, 1003, "Charlie Davis", 850000); // $8500.00
    createAccount(accList, 1004, "Diana Prince", 45000);   // $450.00
    createAccount(accList, 1005, "Ethan Hunt", 2500000);   // $25000.00

    // Chronological Transactions
    performDeposit(accList, txList, 1001, 100000, nextTxId);    // Alice deposits $1000.00
    performWithdrawal(accList, txList, 1002, 30000, nextTxId);  // Bob withdraws $300.00
    performTransfer(accList, txList, 1003, 1004, 250000, nextTxId); // Charlie transfers $2500.00 to Diana
    performTransfer(accList, txList, 1005, 1001, 150000, nextTxId); // Ethan transfers $1500.00 to Alice
    performDeposit(accList, txList, 1004, 75000, nextTxId);     // Diana deposits $750.00
    performWithdrawal(accList, txList, 1005, 500000, nextTxId); // Ethan withdraws $5000.00
    performTransfer(accList, txList, 1001, 1002, 80000, nextTxId);   // Alice transfers $800.00 to Bob
    performTransfer(accList, txList, 1002, 1003, 110000, nextTxId);  // Bob transfers $1100.00 to Charlie

    printf("--- LEDGER PRE-POPULATION COMPLETE ---\n\n");
}

// ==========================================
// 7. MAIN INTERACTIVE CONSOLE
// ==========================================

int main() {
    struct AccountList accountList;
    struct TransactionList transactionList;
    initAccountList(&accountList);
    initTransactionList(&transactionList);

    int nextTxId = 10001;

    // Run mock data preparation
    runMockSimulation(&accountList, &transactionList, &nextTxId);

    int choice = -1;
    while (choice != 0) {
        printf("\n============================================\n");
        printf("         APEX CORE BANKING SUITE (C)        \n");
        printf("============================================\n");
        printf(" 1. Create New Customer Account\n");
        printf(" 2. Perform Deposit\n");
        printf(" 3. Perform Withdrawal\n");
        printf(" 4. Perform Transfer\n");
        printf(" 5. Display Accounts (Chronological Ledger)\n");
        printf(" 6. Display Accounts (Radix Sorted by Balance)\n");
        printf(" 7. Display Transactions (Chronological Ledger)\n");
        printf(" 8. Display Transactions (Radix Sorted by Amount)\n");
        printf(" 0. Clean & Exit Program\n");
        printf("============================================\n");
        printf("Enter selection (0-8): ");
        
        if (scanf("%d", &choice) != 1) {
            printf("[ERROR] Invalid numeric input.\n");
            clearInputBuffer();
            choice = -1;
            continue;
        }
        clearInputBuffer();

        switch (choice) {
            case 1: {
                int id;
                char name[100];
                double initDeposit;
                printf("Enter New Account ID (Integer): ");
                if (scanf("%d", &id) != 1) {
                    printf("[ERROR] Account ID must be an integer.\n");
                    clearInputBuffer();
                    break;
                }
                clearInputBuffer();
                
                printf("Enter Account Owner Name: ");
                fgets(name, sizeof(name), stdin);
                // Strip trailing newline character from fgets
                name[strcspn(name, "\n")] = '\0';

                printf("Enter Initial Deposit (in Dollars e.g. 500.50): ");
                if (scanf("%lf", &initDeposit) != 1) {
                    printf("[ERROR] Deposit must be a number.\n");
                    clearInputBuffer();
                    break;
                }
                clearInputBuffer();
                
                int cents = (int)(initDeposit * 100.0 + 0.5);
                createAccount(&accountList, id, name, cents);
                break;
            }
            case 2: {
                int id;
                double amt;
                printf("Enter Account ID: ");
                if (scanf("%d", &id) != 1) {
                    printf("[ERROR] Account ID must be an integer.\n");
                    clearInputBuffer();
                    break;
                }
                clearInputBuffer();
                printf("Enter Deposit Amount (in Dollars): ");
                if (scanf("%lf", &amt) != 1) {
                    printf("[ERROR] Amount must be a number.\n");
                    clearInputBuffer();
                    break;
                }
                clearInputBuffer();

                int cents = (int)(amt * 100.0 + 0.5);
                performDeposit(&accountList, &transactionList, id, cents, &nextTxId);
                break;
            }
            case 3: {
                int id;
                double amt;
                printf("Enter Account ID: ");
                if (scanf("%d", &id) != 1) {
                    printf("[ERROR] Account ID must be an integer.\n");
                    clearInputBuffer();
                    break;
                }
                clearInputBuffer();
                printf("Enter Withdrawal Amount (in Dollars): ");
                if (scanf("%lf", &amt) != 1) {
                    printf("[ERROR] Amount must be a number.\n");
                    clearInputBuffer();
                    break;
                }
                clearInputBuffer();

                int cents = (int)(amt * 100.0 + 0.5);
                performWithdrawal(&accountList, &transactionList, id, cents, &nextTxId);
                break;
            }
            case 4: {
                int src, dest;
                double amt;
                printf("Enter Source Account ID: ");
                if (scanf("%d", &src) != 1) {
                    printf("[ERROR] Source Account ID must be an integer.\n");
                    clearInputBuffer();
                    break;
                }
                clearInputBuffer();
                printf("Enter Destination Account ID: ");
                if (scanf("%d", &dest) != 1) {
                    printf("[ERROR] Destination Account ID must be an integer.\n");
                    clearInputBuffer();
                    break;
                }
                clearInputBuffer();
                printf("Enter Transfer Amount (in Dollars): ");
                if (scanf("%lf", &amt) != 1) {
                    printf("[ERROR] Amount must be a number.\n");
                    clearInputBuffer();
                    break;
                }
                clearInputBuffer();

                int cents = (int)(amt * 100.0 + 0.5);
                performTransfer(&accountList, &transactionList, src, dest, cents, &nextTxId);
                break;
            }
            case 5: {
                printf("\n--- CHRONOLOGICAL CUSTOMER LEDGER ---\n");
                printf("%-15s %-25s %15s\n", "Account ID", "Owner Name", "Balance");
                printf("------------------------------------------------------------\n");
                for (int i = 0; i < accountList.size; i++) {
                    char balStr[30];
                    formatCurrency(accountList.data[i].balance, balStr);
                    printf("%-15d %-25s %15s\n", accountList.data[i].accountId, accountList.data[i].ownerName, balStr);
                }
                break;
            }
            case 6: {
                printf("\n--- RADIX SORTED ACCOUNTS (BALANCES DESCENDING) ---\n");
                int n = accountList.size;
                // Allocate dynamic copy
                struct Account* temp = (struct Account*)malloc(n * sizeof(struct Account));
                for (int i = 0; i < n; i++) temp[i] = accountList.data[i];
                
                // Perform LSD Radix Sort
                radixSortAccounts(temp, n);
                // Reverse to get descending order
                reverseAccounts(temp, n);
                
                printf("%-6s %-15s %-25s %15s\n", "Rank", "Account ID", "Owner Name", "Balance");
                printf("--------------------------------------------------------------------\n");
                for (int i = 0; i < n; i++) {
                    char balStr[30];
                    formatCurrency(temp[i].balance, balStr);
                    printf("#%-5d %-15d %-25s %15s\n", i + 1, temp[i].accountId, temp[i].ownerName, balStr);
                }
                free(temp);
                break;
            }
            case 7: {
                printf("\n--- CHRONOLOGICAL TRANSACTION LEDGER ---\n");
                printf("%-10s %-12s %-12s %-12s %-22s %12s\n", "Tx ID", "Type", "Source", "Dest", "Timestamp", "Amount");
                printf("--------------------------------------------------------------------------------------\n");
                for (int i = 0; i < transactionList.size; i++) {
                    char amtStr[30];
                    formatCurrency(transactionList.data[i].amount, amtStr);
                    
                    char srcStr[15];
                    if (transactionList.data[i].sourceAccountId == -1) strcpy(srcStr, "EXTERNAL");
                    else sprintf(srcStr, "ACC-%d", transactionList.data[i].sourceAccountId);

                    char destStr[15];
                    if (transactionList.data[i].destinationAccountId == -1) strcpy(destStr, "EXTERNAL");
                    else sprintf(destStr, "ACC-%d", transactionList.data[i].destinationAccountId);

                    printf("TX-%-7d %-12s %-12s %-12s %-22s %12s\n", 
                           transactionList.data[i].transactionId, 
                           transactionList.data[i].type, 
                           srcStr, 
                           destStr, 
                           transactionList.data[i].timestamp, 
                           amtStr);
                }
                break;
            }
            case 8: {
                printf("\n--- RADIX SORTED TRANSACTIONS (AMOUNT DESCENDING) ---\n");
                int n = transactionList.size;
                struct Transaction* temp = (struct Transaction*)malloc(n * sizeof(struct Transaction));
                for (int i = 0; i < n; i++) temp[i] = transactionList.data[i];
                
                // Perform LSD Radix Sort
                radixSortTransactions(temp, n);
                // Reverse to get descending order
                reverseTransactions(temp, n);

                printf("%-6s %-10s %-12s %-12s %-12s %-22s %12s\n", "Rank", "Tx ID", "Type", "Source", "Dest", "Timestamp", "Amount");
                printf("----------------------------------------------------------------------------------------------\n");
                for (int i = 0; i < n; i++) {
                    char amtStr[30];
                    formatCurrency(temp[i].amount, amtStr);
                    
                    char srcStr[15];
                    if (temp[i].sourceAccountId == -1) strcpy(srcStr, "EXTERNAL");
                    else sprintf(srcStr, "ACC-%d", temp[i].sourceAccountId);

                    char destStr[15];
                    if (temp[i].destinationAccountId == -1) strcpy(destStr, "EXTERNAL");
                    else sprintf(destStr, "ACC-%d", temp[i].destinationAccountId);

                    printf("#%-5d TX-%-7d %-12s %-12s %-12s %-22s %12s\n", 
                           i + 1,
                           temp[i].transactionId, 
                           temp[i].type, 
                           srcStr, 
                           destStr, 
                           temp[i].timestamp, 
                           amtStr);
                }
                free(temp);
                break;
            }
            case 0:
                printf("[INFO] Terminating Banking Suite. Cleaning resources...\n");
                break;
            default:
                printf("[ERROR] Choice out of bounds. Select 0-8.\n");
                break;
        }
    }

    // Free dynamic memory allocations
    freeAccountList(&accountList);
    freeTransactionList(&transactionList);
    printf("[INFO] Memory freed. Clean exit completed.\n");
    return 0;
}
