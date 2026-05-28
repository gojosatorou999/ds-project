#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstring>
#include <ctime>

// ==========================================
// 1. DATA STRUCTURES (Pure C/C++)
// ==========================================

struct Account {
    int accountId;
    char ownerName[100];
    int balance; // stored in cents (to allow Radix Sort on integers)
};

struct AccountList {
    Account* data;
    int size;
    int capacity;
};

struct Transaction {
    int transactionId;
    int sourceAccountId;      // -1 for Deposit, external
    int destinationAccountId; // -1 for Withdrawal, external
    int amount;               // absolute transaction amount in cents (must be non-negative)
    char type[20];            // "DEPOSIT", "WITHDRAWAL", "TRANSFER"
    char timestamp[30];
};

struct TransactionList {
    Transaction* data;
    int size;
    int capacity;
};

// ==========================================
// 2. MEMORY MANAGEMENT UTILITIES
// ==========================================

void initAccountList(AccountList& list) {
    list.size = 0;
    list.capacity = 4;
    list.data = new Account[list.capacity];
}

void addAccount(AccountList& list, const Account& acc) {
    if (list.size >= list.capacity) {
        list.capacity *= 2;
        Account* newData = new Account[list.capacity];
        for (int i = 0; i < list.size; ++i) {
            newData[i] = list.data[i];
        }
        delete[] list.data;
        list.data = newData;
    }
    list.data[list.size++] = acc;
}

void freeAccountList(AccountList& list) {
    delete[] list.data;
    list.data = nullptr;
    list.size = 0;
    list.capacity = 0;
}

void initTransactionList(TransactionList& list) {
    list.size = 0;
    list.capacity = 4;
    list.data = new Transaction[list.capacity];
}

void addTransaction(TransactionList& list, const Transaction& tx) {
    if (list.size >= list.capacity) {
        list.capacity *= 2;
        Transaction* newData = new Transaction[list.capacity];
        for (int i = 0; i < list.size; ++i) {
            newData[i] = list.data[i];
        }
        delete[] list.data;
        list.data = newData;
    }
    list.data[list.size++] = tx;
}

void freeTransactionList(TransactionList& list) {
    delete[] list.data;
    list.data = nullptr;
    list.size = 0;
    list.capacity = 0;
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
        strncpy(buffer, "2026-05-28 23:30:00", maxLen);
    }
}

// Format cents to dollars/euros style string e.g. 1050 cents -> "$10.50"
void formatCurrency(int cents, char* buffer) {
    int dollars = cents / 100;
    int remainingCents = cents % 100;
    if (remainingCents < 0) remainingCents = -remainingCents;
    sprintf(buffer, "$%d.%02d", dollars, remainingCents);
}

// ==========================================
// 4. RADIX SORT ALGORITHMS
// ==========================================

// Stable Counting Sort helper to sort Accounts by Balance based on specific digit
void countSortAccounts(Account* arr, int n, int exp) {
    Account* output = new Account[n];
    int count[10] = {0};

    // Store count of occurrences of digit (arr[i].balance / exp) % 10
    for (int i = 0; i < n; i++) {
        int digit = (arr[i].balance / exp) % 10;
        count[digit]++;
    }

    // Change count[i] so that count[i] now contains actual position of this digit in output[]
    for (int i = 1; i < 10; i++) {
        count[i] += count[i - 1];
    }

    // Build the output array (looping backwards maintains stable sorting)
    for (int i = n - 1; i >= 0; i--) {
        int digit = (arr[i].balance / exp) % 10;
        output[count[digit] - 1] = arr[i];
        count[digit]--;
    }

    // Copy the output array to arr[]
    for (int i = 0; i < n; i++) {
        arr[i] = output[i];
    }

    delete[] output;
}

// Least Significant Digit (LSD) Radix Sort for Accounts by Balance (ascending)
void radixSortAccounts(Account* arr, int n) {
    if (n <= 1) return;

    // Find the maximum balance to determine the number of digits
    int maxBalance = arr[0].balance;
    for (int i = 1; i < n; i++) {
        if (arr[i].balance > maxBalance) {
            maxBalance = arr[i].balance;
        }
    }

    // Do counting sort for every digit. exp is 10^i where i is current digit place.
    for (int exp = 1; maxBalance / exp > 0; exp *= 10) {
        countSortAccounts(arr, n, exp);
    }
}

// Stable Counting Sort helper to sort Transactions by Amount based on specific digit
void countSortTransactions(Transaction* arr, int n, int exp) {
    Transaction* output = new Transaction[n];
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

    delete[] output;
}

// Least Significant Digit (LSD) Radix Sort for Transactions by Amount (ascending)
void radixSortTransactions(Transaction* arr, int n) {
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

// Utility to reverse arrays (useful to convert ascending radix sort results to descending orders)
template <typename T>
void reverseArray(T* arr, int n) {
    int start = 0;
    int end = n - 1;
    while (start < end) {
        T temp = arr[start];
        arr[start] = arr[end];
        arr[end] = temp;
        start++;
        end--;
    }
}

// ==========================================
// 5. BANK SIMULATOR LOGIC
// ==========================================

Account* findAccount(AccountList& list, int id) {
    for (int i = 0; i < list.size; ++i) {
        if (list.data[i].accountId == id) {
            return &list.data[i];
        }
    }
    return nullptr;
}

bool createAccount(AccountList& accountList, int id, const char* name, int initialDepositCents) {
    if (findAccount(accountList, id) != nullptr) {
        std::cout << "[ERROR] Account ID " << id << " already exists.\n";
        return false;
    }
    if (initialDepositCents < 0) {
        std::cout << "[ERROR] Initial deposit cannot be negative.\n";
        return false;
    }

    Account acc;
    acc.accountId = id;
    strncpy(acc.ownerName, name, sizeof(acc.ownerName) - 1);
    acc.ownerName[sizeof(acc.ownerName) - 1] = '\0';
    acc.balance = initialDepositCents;

    addAccount(accountList, acc);
    std::cout << "[SUCCESS] Account created for " << name << " (ID: " << id << ") with initial balance of ";
    char cur[30];
    formatCurrency(initialDepositCents, cur);
    std::cout << cur << ".\n";
    return true;
}

bool performDeposit(AccountList& accountList, TransactionList& txList, int accountId, int amountCents, int& nextTxId) {
    Account* acc = findAccount(accountList, accountId);
    if (acc == nullptr) {
        std::cout << "[ERROR] Account " << accountId << " not found for deposit.\n";
        return false;
    }
    if (amountCents <= 0) {
        std::cout << "[ERROR] Deposit amount must be positive.\n";
        return false;
    }

    acc->balance += amountCents;

    Transaction tx;
    tx.transactionId = nextTxId++;
    tx.sourceAccountId = -1; // External deposit
    tx.destinationAccountId = accountId;
    tx.amount = amountCents;
    strcpy(tx.type, "DEPOSIT");
    getTimestamp(tx.timestamp, sizeof(tx.timestamp));

    addTransaction(txList, tx);
    std::cout << "[SUCCESS] Deposited ";
    char cur[30];
    formatCurrency(amountCents, cur);
    std::cout << cur << " to Account ID: " << accountId << ". New Balance: ";
    formatCurrency(acc->balance, cur);
    std::cout << cur << ".\n";
    return true;
}

bool performWithdrawal(AccountList& accountList, TransactionList& txList, int accountId, int amountCents, int& nextTxId) {
    Account* acc = findAccount(accountList, accountId);
    if (acc == nullptr) {
        std::cout << "[ERROR] Account " << accountId << " not found for withdrawal.\n";
        return false;
    }
    if (amountCents <= 0) {
        std::cout << "[ERROR] Withdrawal amount must be positive.\n";
        return false;
    }
    if (acc->balance < amountCents) {
        std::cout << "[ERROR] Insufficient funds in Account " << accountId << ". Transaction declined.\n";
        return false;
    }

    acc->balance -= amountCents;

    Transaction tx;
    tx.transactionId = nextTxId++;
    tx.sourceAccountId = accountId;
    tx.destinationAccountId = -1; // External withdrawal
    tx.amount = amountCents;
    strcpy(tx.type, "WITHDRAWAL");
    getTimestamp(tx.timestamp, sizeof(tx.timestamp));

    addTransaction(txList, tx);
    std::cout << "[SUCCESS] Withdrew ";
    char cur[30];
    formatCurrency(amountCents, cur);
    std::cout << cur << " from Account ID: " << accountId << ". New Balance: ";
    formatCurrency(acc->balance, cur);
    std::cout << cur << ".\n";
    return true;
}

bool performTransfer(AccountList& accountList, TransactionList& txList, int srcId, int destId, int amountCents, int& nextTxId) {
    if (srcId == destId) {
        std::cout << "[ERROR] Sender and receiver accounts cannot be the same.\n";
        return false;
    }
    Account* src = findAccount(accountList, srcId);
    Account* dest = findAccount(accountList, destId);

    if (src == nullptr) {
        std::cout << "[ERROR] Source Account " << srcId << " not found.\n";
        return false;
    }
    if (dest == nullptr) {
        std::cout << "[ERROR] Destination Account " << destId << " not found.\n";
        return false;
    }
    if (amountCents <= 0) {
        std::cout << "[ERROR] Transfer amount must be positive.\n";
        return false;
    }
    if (src->balance < amountCents) {
        std::cout << "[ERROR] Insufficient funds in Source Account " << srcId << ". Transfer failed.\n";
        return false;
    }

    src->balance -= amountCents;
    dest->balance += amountCents;

    Transaction tx;
    tx.transactionId = nextTxId++;
    tx.sourceAccountId = srcId;
    tx.destinationAccountId = destId;
    tx.amount = amountCents;
    strcpy(tx.type, "TRANSFER");
    getTimestamp(tx.timestamp, sizeof(tx.timestamp));

    addTransaction(txList, tx);
    std::cout << "[SUCCESS] Transferred ";
    char cur[30];
    formatCurrency(amountCents, cur);
    std::cout << cur << " from Account " << srcId << " to Account " << destId << ".\n";
    return true;
}

// ==========================================
// 6. DYNAMIC HTML GENERATOR (For Presentability)
// ==========================================

void generateHTMLReport(const AccountList& accountList, const TransactionList& txList, const char* filename) {
    std::ofstream html(filename);
    if (!html.is_open()) {
        std::cout << "[ERROR] Failed to open " << filename << " for writing.\n";
        return;
    }

    // Deep copy arrays so we can sort them without modifying original chronological lists
    int numAccounts = accountList.size;
    Account* sortedAccounts = new Account[numAccounts];
    for (int i = 0; i < numAccounts; i++) {
        sortedAccounts[i] = accountList.data[i];
    }

    int numTx = txList.size;
    Transaction* sortedTransactions = new Transaction[numTx];
    for (int i = 0; i < numTx; i++) {
        sortedTransactions[i] = txList.data[i];
    }

    // Apply Radix Sort to sorted copies
    radixSortAccounts(sortedAccounts, numAccounts);
    reverseArray(sortedAccounts, numAccounts); // Convert to descending (largest balance first)

    radixSortTransactions(sortedTransactions, numTx);
    reverseArray(sortedTransactions, numTx); // Convert to descending (highest value transaction first)

    // Calculate general stats
    int totalDeposits = 0;
    for (int i = 0; i < numAccounts; i++) {
        totalDeposits += sortedAccounts[i].balance;
    }
    char totalDepositsStr[30];
    formatCurrency(totalDeposits, totalDepositsStr);

    // HTML Output Structure (Clean presentable HTML, with simple layout structure and inline color parameters)
    html << "<!DOCTYPE html>\n";
    html << "<html>\n";
    html << "<head>\n";
    html << "    <title>Apex Ledger - Core Banking Report</title>\n";
    html << "</head>\n";
    html << "<body style=\"font-family: Arial, sans-serif; background-color: #f4f6f9; margin: 0; padding: 20px; color: #333;\">\n";

    // Header banner
    html << "    <div style=\"background: linear-gradient(135deg, #1e3c72, #2a5298); color: white; padding: 25px; border-radius: 8px; margin-bottom: 25px; box-shadow: 0 4px 6px rgba(0,0,0,0.1);\">\n";
    html << "        <h1 style=\"margin: 0; font-size: 28px;\">Apex Ledger Simulation Suite</h1>\n";
    html << "        <p style=\"margin: 5px 0 0 0; font-size: 14px; opacity: 0.8;\">Demonstrating Core Banking Ledgers, Custom Data Structures & Radix Sort Auditing</p>\n";
    html << "    </div>\n";

    // Summary Cards Section
    html << "    <div style=\"display: table; width: 100%; margin-bottom: 25px; border-spacing: 15px 0; margin-left: -15px; margin-right: -15px;\">\n";
    
    // Card 1: Total Assets Under Management
    html << "        <div style=\"display: table-cell; background: white; padding: 20px; border-radius: 8px; box-shadow: 0 2px 4px rgba(0,0,0,0.05); width: 33%;\">\n";
    html << "            <p style=\"margin: 0; font-size: 12px; text-transform: uppercase; color: #777; font-weight: bold;\">Total Deposits (AUM)</p>\n";
    html << "            <h2 style=\"margin: 10px 0 0 0; color: #1e3c72;\">" << totalDepositsStr << "</h2>\n";
    html << "        </div>\n";

    // Card 2: Active Accounts
    html << "        <div style=\"display: table-cell; background: white; padding: 20px; border-radius: 8px; box-shadow: 0 2px 4px rgba(0,0,0,0.05); width: 33%;\">\n";
    html << "            <p style=\"margin: 0; font-size: 12px; text-transform: uppercase; color: #777; font-weight: bold;\">Active Accounts</p>\n";
    html << "            <h2 style=\"margin: 10px 0 0 0; color: #2e7d32;\">" << numAccounts << " Accounts</h2>\n";
    html << "        </div>\n";

    // Card 3: Total Transactions Logged
    html << "        <div style=\"display: table-cell; background: white; padding: 20px; border-radius: 8px; box-shadow: 0 2px 4px rgba(0,0,0,0.05); width: 33%;\">\n";
    html << "            <p style=\"margin: 0; font-size: 12px; text-transform: uppercase; color: #777; font-weight: bold;\">Total Transactions Audited</p>\n";
    html << "            <h2 style=\"margin: 10px 0 0 0; color: #c62828;\">" << numTx << " Entries</h2>\n";
    html << "        </div>\n";
    html << "    </div>\n";

    // Section 1: Customer Accounts Sorted by Balance (Radix Sort Ascending reversed to Descending)
    html << "    <div style=\"background: white; padding: 20px; border-radius: 8px; box-shadow: 0 2px 4px rgba(0,0,0,0.05); margin-bottom: 25px;\">\n";
    html << "        <h2 style=\"margin-top: 0; margin-bottom: 15px; color: #1e3c72; border-bottom: 2px solid #f0f0f0; padding-bottom: 10px;\">Customer Accounts (Sorted by Balance Descending via Radix Sort)</h2>\n";
    html << "        <table border=\"0\" cellpadding=\"12\" cellspacing=\"0\" style=\"width: 100%; border-collapse: collapse;\">\n";
    html << "            <thead>\n";
    html << "                <tr style=\"background-color: #f8f9fa; text-align: left; border-bottom: 2px solid #ddd;\">\n";
    html << "                    <th>Rank</th>\n";
    html << "                    <th>Account ID</th>\n";
    html << "                    <th>Customer Name</th>\n";
    html << "                    <th style=\"text-align: right;\">Balance</th>\n";
    html << "                </tr>\n";
    html << "            </thead>\n";
    html << "            <tbody>\n";
    for (int i = 0; i < numAccounts; i++) {
        char balStr[30];
        formatCurrency(sortedAccounts[i].balance, balStr);
        html << "                <tr style=\"border-bottom: 1px solid #eee;\">\n";
        html << "                    <td style=\"font-weight: bold; color: #777;\">#" << (i + 1) << "</td>\n";
        html << "                    <td><code>" << sortedAccounts[i].accountId << "</code></td>\n";
        html << "                    <td style=\"font-weight: bold;\">" << sortedAccounts[i].ownerName << "</td>\n";
        html << "                    <td style=\"text-align: right; font-weight: bold; color: #2e7d32;\">" << balStr << "</td>\n";
        html << "                </tr>\n";
    }
    html << "            </tbody>\n";
    html << "        </table>\n";
    html << "    </div>\n";

    // Section 2: Ledger Transactions Sorted by Amount (Radix Sort Ascending reversed to Descending)
    html << "    <div style=\"background: white; padding: 20px; border-radius: 8px; box-shadow: 0 2px 4px rgba(0,0,0,0.05);\">\n";
    html << "        <h2 style=\"margin-top: 0; margin-bottom: 15px; color: #1e3c72; border-bottom: 2px solid #f0f0f0; padding-bottom: 10px;\">Audited Ledger Transactions (Sorted by Value Descending via Radix Sort)</h2>\n";
    html << "        <table border=\"0\" cellpadding=\"12\" cellspacing=\"0\" style=\"width: 100%; border-collapse: collapse;\">\n";
    html << "            <thead>\n";
    html << "                <tr style=\"background-color: #f8f9fa; text-align: left; border-bottom: 2px solid #ddd;\">\n";
    html << "                    <th>Tx ID</th>\n";
    html << "                    <th>Type</th>\n";
    html << "                    <th>Source ID</th>\n";
    html << "                    <th>Destination ID</th>\n";
    html << "                    <th>Timestamp</th>\n";
    html << "                    <th style=\"text-align: right;\">Amount</th>\n";
    html << "                </tr>\n";
    html << "            </thead>\n";
    html << "            <tbody>\n";
    for (int i = 0; i < numTx; i++) {
        char amtStr[30];
        formatCurrency(sortedTransactions[i].amount, amtStr);
        
        // Highlight larger amounts for "high value transaction auditing"
        const char* rowBg = "";
        if (sortedTransactions[i].amount >= 50000) { // Large transactions >= $500.00 highlighted light red
            rowBg = "background-color: #ffebee;";
        } else if (i % 2 == 1) {
            rowBg = "background-color: #fafafa;";
        }

        html << "                <tr style=\"border-bottom: 1px solid #eee; " << rowBg << "\">\n";
        html << "                    <td><code>TX-" << sortedTransactions[i].transactionId << "</code></td>\n";
        
        // Custom badge styling based on type
        if (strcmp(sortedTransactions[i].type, "DEPOSIT") == 0) {
            html << "                    <td><span style=\"background-color: #e8f5e9; color: #2e7d32; padding: 4px 8px; border-radius: 4px; font-size: 12px; font-weight: bold;\">DEPOSIT</span></td>\n";
        } else if (strcmp(sortedTransactions[i].type, "WITHDRAWAL") == 0) {
            html << "                    <td><span style=\"background-color: #ffebee; color: #c62828; padding: 4px 8px; border-radius: 4px; font-size: 12px; font-weight: bold;\">WITHDRAW</span></td>\n";
        } else {
            html << "                    <td><span style=\"background-color: #e3f2fd; color: #1565c0; padding: 4px 8px; border-radius: 4px; font-size: 12px; font-weight: bold;\">TRANSFER</span></td>\n";
        }

        // Source ID
        if (sortedTransactions[i].sourceAccountId == -1) {
            html << "                    <td style=\"color: #999; font-style: italic;\">External (Deposit)</td>\n";
        } else {
            html << "                    <td><code>ACC-" << sortedTransactions[i].sourceAccountId << "</code></td>\n";
        }

        // Destination ID
        if (sortedTransactions[i].destinationAccountId == -1) {
            html << "                    <td style=\"color: #999; font-style: italic;\">External (Withdrawal)</td>\n";
        } else {
            html << "                    <td><code>ACC-" << sortedTransactions[i].destinationAccountId << "</code></td>\n";
        }

        html << "                    <td>" << sortedTransactions[i].timestamp << "</td>\n";
        html << "                    <td style=\"text-align: right; font-weight: bold;\">" << amtStr << "</td>\n";
        html << "                </tr>\n";
    }
    html << "            </tbody>\n";
    html << "        </table>\n";
    html << "    </div>\n";

    // Footer signature
    html << "    <div style=\"text-align: center; margin-top: 30px; font-size: 12px; color: #777; border-top: 1px solid #ddd; padding-top: 15px;\">\n";
    html << "        Apex Ledger Simulator Output | Generated statically by running <code>bank_system.cpp</code> in Windows Command Prompt/PowerShell.<br>\n";
    html << "        Implemented with custom pointer-based data structures and Least Significant Digit (LSD) Radix Sort algorithm.\n";
    html << "    </div>\n";

    html << "</body>\n";
    html << "</html>\n";

    // Clean up allocated arrays
    delete[] sortedAccounts;
    delete[] sortedTransactions;

    html.close();
    std::cout << "[SUCCESS] Static presentable statement HTML report written to '" << filename << "'.\n";
}

// ==========================================
// 7. PRE-POPULATED SIMULATION RUNNER
// ==========================================

void runMockSimulation(AccountList& accList, TransactionList& txList, int& nextTxId) {
    std::cout << "\n--- PRE-POPULATING BANK LEDGER SIMULATION ---\n";
    
    // Create baseline accounts
    createAccount(accList, 1001, "Alice Smith", 500000);   // $5000.00
    createAccount(accList, 1002, "Bob Miller", 120000);    // $1200.00
    createAccount(accList, 1003, "Charlie Davis", 850000); // $8500.00
    createAccount(accList, 1004, "Diana Prince", 45000);   // $450.00
    createAccount(accList, 1005, "Ethan Hunt", 2500000);   // $25000.00

    // Execute mock transactions
    performDeposit(accList, txList, 1001, 100000, nextTxId);    // Alice deposits $1000.00
    performWithdrawal(accList, txList, 1002, 30000, nextTxId);  // Bob withdraws $300.00
    performTransfer(accList, txList, 1003, 1004, 250000, nextTxId); // Charlie transfers $2500.00 to Diana
    performTransfer(accList, txList, 1005, 1001, 150000, nextTxId); // Ethan transfers $1500.00 to Alice
    performDeposit(accList, txList, 1004, 75000, nextTxId);     // Diana deposits $750.00
    performWithdrawal(accList, txList, 1005, 500000, nextTxId); // Ethan withdraws $5000.00
    performTransfer(accList, txList, 1001, 1002, 80000, nextTxId);   // Alice transfers $800.00 to Bob
    performTransfer(accList, txList, 1002, 1003, 110000, nextTxId);  // Bob transfers $1100.00 to Charlie

    std::cout << "--- LEDGER PRE-POPULATION COMPLETE ---\n\n";
}

// ==========================================
// 8. INTERACTIVE MENU
// ==========================================

int main() {
    AccountList accountList;
    TransactionList transactionList;
    initAccountList(accountList);
    initTransactionList(transactionList);

    int nextTxId = 10001;

    // Run standard prepopulation to make sure data is present instantly
    runMockSimulation(accountList, transactionList, nextTxId);

    // Initial statement export
    generateHTMLReport(accountList, transactionList, "report.html");

    int choice = -1;
    while (choice != 0) {
        std::cout << "\n============================================\n";
        std::cout << "         APEX CORE BANKING SUITE            \n";
        std::cout << "============================================\n";
        std::cout << " 1. Create New Customer Account\n";
        std::cout << " 2. Perform Deposit\n";
        std::cout << " 3. Perform Withdrawal\n";
        std::cout << " 4. Perform Transfer\n";
        std::cout << " 5. Display Accounts (Console - Chronological)\n";
        std::cout << " 6. Display Accounts (Console - Radix Sorted by Balance)\n";
        std::cout << " 7. Display Transactions (Console - Chronological)\n";
        std::cout << " 8. Display Transactions (Console - Radix Sorted by Value)\n";
        std::cout << " 9. Export State to HTML Statement Report\n";
        std::cout << " 0. Save & Exit Program\n";
        std::cout << "============================================\n";
        std::cout << "Enter selection (0-9): ";
        
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            std::cout << "[ERROR] Invalid selection. Try again.\n";
            continue;
        }

        switch (choice) {
            case 1: {
                int id;
                char name[100];
                double initDeposit;
                std::cout << "Enter New Account ID (Integer): ";
                std::cin >> id;
                std::cin.ignore();
                std::cout << "Enter Account Owner Name: ";
                std::cin.getline(name, 100);
                std::cout << "Enter Initial Deposit (in Dollars e.g. 500.50): ";
                std::cin >> initDeposit;
                
                int cents = static_cast<int>(initDeposit * 100.0 + 0.5);
                createAccount(accountList, id, name, cents);
                generateHTMLReport(accountList, transactionList, "report.html");
                break;
            }
            case 2: {
                int id;
                double amt;
                std::cout << "Enter Account ID: ";
                std::cin >> id;
                std::cout << "Enter Deposit Amount (in Dollars): ";
                std::cin >> amt;

                int cents = static_cast<int>(amt * 100.0 + 0.5);
                performDeposit(accountList, transactionList, id, cents, nextTxId);
                generateHTMLReport(accountList, transactionList, "report.html");
                break;
            }
            case 3: {
                int id;
                double amt;
                std::cout << "Enter Account ID: ";
                std::cin >> id;
                std::cout << "Enter Withdrawal Amount (in Dollars): ";
                std::cin >> amt;

                int cents = static_cast<int>(amt * 100.0 + 0.5);
                performWithdrawal(accountList, transactionList, id, cents, nextTxId);
                generateHTMLReport(accountList, transactionList, "report.html");
                break;
            }
            case 4: {
                int src, dest;
                double amt;
                std::cout << "Enter Source Account ID: ";
                std::cin >> src;
                std::cout << "Enter Destination Account ID: ";
                std::cin >> dest;
                std::cout << "Enter Transfer Amount (in Dollars): ";
                std::cin >> amt;

                int cents = static_cast<int>(amt * 100.0 + 0.5);
                performTransfer(accountList, transactionList, src, dest, cents, nextTxId);
                generateHTMLReport(accountList, transactionList, "report.html");
                break;
            }
            case 5: {
                std::cout << "\n--- CHRONOLOGICAL ACCOUNT LEDGER ---\n";
                std::cout << std::left << std::setw(12) << "Account ID" << std::setw(25) << "Owner Name" << std::right << std::setw(15) << "Balance" << "\n";
                std::cout << "---------------------------------------------------------\n";
                for (int i = 0; i < accountList.size; i++) {
                    char balStr[30];
                    formatCurrency(accountList.data[i].balance, balStr);
                    std::cout << std::left << std::setw(12) << accountList.data[i].accountId 
                              << std::setw(25) << accountList.data[i].ownerName 
                              << std::right << std::setw(15) << balStr << "\n";
                }
                break;
            }
            case 6: {
                std::cout << "\n--- RADIX SORTED ACCOUNTS (BALANCES DESCENDING) ---\n";
                // Clone
                int n = accountList.size;
                Account* temp = new Account[n];
                for (int i = 0; i < n; i++) temp[i] = accountList.data[i];
                // Radix Sort
                radixSortAccounts(temp, n);
                reverseArray(temp, n);
                // Print
                std::cout << std::left << std::setw(6) << "Rank" << std::setw(12) << "Account ID" << std::setw(25) << "Owner Name" << std::right << std::setw(15) << "Balance" << "\n";
                std::cout << "----------------------------------------------------------------------\n";
                for (int i = 0; i < n; i++) {
                    char balStr[30];
                    formatCurrency(temp[i].balance, balStr);
                    std::cout << std::left << std::setw(6) << (i + 1)
                              << std::setw(12) << temp[i].accountId 
                              << std::setw(25) << temp[i].ownerName 
                              << std::right << std::setw(15) << balStr << "\n";
                }
                delete[] temp;
                break;
            }
            case 7: {
                std::cout << "\n--- CHRONOLOGICAL TRANSACTION LEDGER ---\n";
                std::cout << std::left << std::setw(10) << "Tx ID" << std::setw(12) << "Type" << std::setw(10) << "Src ID" << std::setw(10) << "Dest ID" << std::setw(22) << "Timestamp" << std::right << std::setw(12) << "Amount" << "\n";
                std::cout << "--------------------------------------------------------------------------------xxxxxxxx\n";
                for (int i = 0; i < transactionList.size; i++) {
                    char amtStr[30];
                    formatCurrency(transactionList.data[i].amount, amtStr);
                    
                    char srcStr[15];
                    if (transactionList.data[i].sourceAccountId == -1) strcpy(srcStr, "EXTERNAL");
                    else sprintf(srcStr, "%d", transactionList.data[i].sourceAccountId);

                    char destStr[15];
                    if (transactionList.data[i].destinationAccountId == -1) strcpy(destStr, "EXTERNAL");
                    else sprintf(destStr, "%d", transactionList.data[i].destinationAccountId);

                    std::cout << std::left << std::setw(10) << transactionList.data[i].transactionId
                              << std::setw(12) << transactionList.data[i].type
                              << std::setw(10) << srcStr
                              << std::setw(10) << destStr
                              << std::setw(22) << transactionList.data[i].timestamp
                              << std::right << std::setw(12) << amtStr << "\n";
                }
                break;
            }
            case 8: {
                std::cout << "\n--- RADIX SORTED TRANSACTIONS (AMOUNT DESCENDING) ---\n";
                // Clone
                int n = transactionList.size;
                Transaction* temp = new Transaction[n];
                for (int i = 0; i < n; i++) temp[i] = transactionList.data[i];
                // Radix Sort
                radixSortTransactions(temp, n);
                reverseArray(temp, n);
                // Print
                std::cout << std::left << std::setw(6) << "Rank" << std::setw(10) << "Tx ID" << std::setw(12) << "Type" << std::setw(10) << "Src ID" << std::setw(10) << "Dest ID" << std::setw(22) << "Timestamp" << std::right << std::setw(12) << "Amount" << "\n";
                std::cout << "--------------------------------------------------------------------------------------------------\n";
                for (int i = 0; i < n; i++) {
                    char amtStr[30];
                    formatCurrency(temp[i].amount, amtStr);
                    
                    char srcStr[15];
                    if (temp[i].sourceAccountId == -1) strcpy(srcStr, "EXTERNAL");
                    else sprintf(srcStr, "%d", temp[i].sourceAccountId);

                    char destStr[15];
                    if (temp[i].destinationAccountId == -1) strcpy(destStr, "EXTERNAL");
                    else sprintf(destStr, "%d", temp[i].destinationAccountId);

                    std::cout << std::left << std::setw(6) << (i + 1)
                              << std::setw(10) << temp[i].transactionId
                              << std::setw(12) << temp[i].type
                              << std::setw(10) << srcStr
                              << std::setw(10) << destStr
                              << std::setw(22) << temp[i].timestamp
                              << std::right << std::setw(12) << amtStr << "\n";
                }
                delete[] temp;
                break;
            }
            case 9: {
                generateHTMLReport(accountList, transactionList, "report.html");
                break;
            }
            case 0: {
                std::cout << "[INFO] Exiting Core Banking Suite simulation. Saving reports...\n";
                generateHTMLReport(accountList, transactionList, "report.html");
                break;
            }
            default: {
                std::cout << "[ERROR] Selection out of bounds. Please input a value between 0 and 9.\n";
                break;
            }
        }
    }

    // Free custom dynamically allocated memory lists
    freeAccountList(accountList);
    freeTransactionList(transactionList);
    std::cout << "Memory freed successfully. System clean. Goodbye!\n";
    return 0;
}
