# Apex Ledger: Core Banking Ledger Simulation using Radix Sort and Pure C/C++ Custom Structures

This repository contains a complete Data Structures project exploring the fundamentals of **How Banking Systems Work**. It utilizes custom pointer-based data structures in pure C/C++ (without STL containers or databases) and implements a stable Least Significant Digit (LSD) **Radix Sort** algorithm to sort customer balances and perform high-value transaction auditing. To showcase the simulated bank ledger, the system exports a clean, presentable, and responsive static HTML ledger report.

---

## 1. Abstract
Modern core banking systems are centered around immutable, chronological ledgers, double-entry bookkeeping, and transaction consistency. Because databases can introduce substantial latency in massive distributed networks, fast, high-performance in-memory sorting of banking transactions and accounts is critical for risk management, liquidity tracking, and anti-money laundering (AML) audits. 

This project presents a simulated core banking system built entirely in pure C/C++ utilizing raw pointer-based dynamic array structures (`AccountList` and `TransactionList`). To achieve high-efficiency sorting, we implement a custom Least Significant Digit (LSD) **Radix Sort** that operates in linear time $O(d \cdot (n + k))$ instead of comparison-based $O(n \log n)$ algorithms. The simulator logs real-time deposits, withdrawals, and account-to-account transfers, and dynamically exports this transaction ledger and customer list to a presentable `report.html` dashboard, illustrating the operational workflow of commercial banking systems without relying on third-party frameworks, external CSS, JavaScript, or database layers.

---

## 2. Introduction
At the heart of every financial institution sits the **Core Banking System**, which processes daily financial transactions and updates account ledgers. 

### How Banking Systems Work: Key Concepts
1. **Ledgers**: A ledger is the master book of records containing account information and transaction details. In banking, the ledger is *immutable*—records are only appended, never modified or deleted. To adjust a mistake, an offsetting transaction is logged.
2. **Double-Entry Bookkeeping**: Every transaction involves a transfer of value. A deposit increases the bank's liabilities (customer deposits) and assets (cash). A transfer debiting one account must credit another, ensuring that the ledger remains in absolute balance.
3. **Transaction Logging**: To prevent race conditions, overdrafts, and double-spending, commercial banks log transactions chronologically and serialize transfers.
4. **Compliance & Auditing**: Financial regulations require banks to run periodic reports. For example:
   - **Liquidity & Asset Auditing**: Sorting accounts by balance to identify the bank’s major depositors and calculate total Assets Under Management (AUM).
   - **Anti-Money Laundering (AML) Auditing**: Sorting all transactions by volume or value in real-time to identify suspicious high-value transfers (e.g., transactions exceeding threshold limits like $10,000).

---

## 3. Proposed Work
To model this architecture in a clean, highly efficient C/C++ framework, we design a lightweight memory-efficient architecture:

```
+-------------------------------------------------------------------+
|                        Interactive Command Line UI                 |
+---------------------------------+---------------------------------+
                                  |
                                  v
+---------------------------------+---------------------------------+
|                       Banking Operations Engine                   |
|     - createAccount()               - performWithdrawal()         |
|     - performDeposit()              - performTransfer()           |
+---------------------------------+---------------------------------+
                                  |
                                  v
+---------------------------------+---------------------------------+
|                     Pure C/C++ Custom Ledgers                     |
|     - AccountList (Dynamic Struct Pointer Array)                  |
|     - TransactionList (Dynamic Struct Pointer Array)              |
+---------------------------------+---------------------------------+
                                  |
                                  v
+---------------------------------+---------------------------------+
|                      LSD Radix Sort Module                        |
|   - Sorts Accounts by Balance in $O(d*(n+k))$ time                 |
|   - Sorts Transactions by Amount in $O(d*(n+k))$ time              |
+---------------------------------+---------------------------------+
                                  |
                                  v
+---------------------------------+---------------------------------+
|                    Static HTML Presentability                     |
|   - Dynamically writes ledger tables & audit logs to report.html   |
+-------------------------------------------------------------------+
```

### Pure Data Structures Design
We reject C++ Standard Template Library (STL) containers like `std::vector` or `std::list` in order to demonstrate low-level memory engineering. 

We represent accounts and transactions using raw structures:
- `struct Account`: Holds customer metadata and balance in integer cents (e.g., `$10.50` is stored as `1050`) to enable precise integer arithmetic and facilitate integer Radix Sort.
- `struct Transaction`: Represents an atomic double-entry bookkeeping entry (containing transfer type, source account, destination account, value, and timestamp).
- `struct AccountList` and `struct TransactionList`: Custom dynamically allocated pointer arrays that double their capacity when full, demonstrating manual `new[]`, `delete[]`, and contiguous memory copies.

---

## 4. Algorithm
Standard sorting algorithms (like Quick Sort or Merge Sort) are comparison-based and have a theoretical lower bound of $O(n \log n)$. When sorting massive financial streams, we can exploit the integer nature of transaction amounts (cents) and account numbers to sort in linear time using **Radix Sort**.

### Radix Sort (Least Significant Digit - LSD)
Radix Sort is a non-comparative integer sorting algorithm. It sorts values digit by digit, starting from the least significant digit (1s place) up to the most significant digit (10s, 100s, etc.).

For each digit, a stable sorting algorithm must be used to preserve the relative order of items with identical digits. We implement **Counting Sort** as the stable subroutine.

#### Time & Space Complexity
- **Time Complexity**: $O(d \cdot (n + k))$, where:
  - $n$ is the number of elements to sort.
  - $d$ is the number of digits in the maximum value (keys of length $d$).
  - $k$ is the radix or base of the number system (base 10, so $k = 10$).
  Since $d$ and $k$ are constant for standard financial amounts (e.g., maximum deposit limits are well-bounded), Radix Sort executes in **linear time $O(n)$**, outperforming comparison sorts.
- **Space Complexity**: $O(n + k)$ auxiliary space due to the stable counting sort output buffer.

### Radix Sort Pseudocode
```text
function radixSort(array, size):
    maxVal = getMax(array, size)
    
    // Perform stable counting sort for each digit position (exp = 10^i)
    for exp = 1; maxVal / exp > 0; exp *= 10:
        countingSort(array, size, exp)

function countingSort(array, size, exp):
    output[size]
    count[10] = {0}
    
    // Store frequency of digits at position (val/exp)%10
    for i = 0 to size - 1:
        digit = (array[i].value / exp) % 10
        count[digit]++
        
    // Compute cumulative offsets
    for i = 1 to 9:
        count[i] += count[i-1]
        
    // Build stable output array by traversing input backwards
    for i = size - 1 down to 0:
        digit = (array[i].value / exp) % 10
        output[count[digit] - 1] = array[i]
        count[digit]--
        
    // Copy output back to original array
    for i = 0 to size - 1:
        array[i] = output[i]
```

---

## 5. Code Walkthrough
The source code is contained in [bank_system.cpp](file:///c:/Users/Admin/Documents/aa/1%20(14)/bank_system.cpp). Here are the key structural components:

### 1. Pointer-Based Dynamic Lists
Contiguous pointer-based lists manage customer accounts and log transactions:
```cpp
struct AccountList {
    Account* data;
    int size;
    int capacity;
};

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
```

### 2. Custom LSD Radix Sort implementation
```cpp
void countSortAccounts(Account* arr, int n, int exp) {
    Account* output = new Account[n];
    int count[10] = {0};

    for (int i = 0; i < n; i++) {
        int digit = (arr[i].balance / exp) % 10;
        count[digit]++;
    }
    for (int i = 1; i < 10; i++) {
        count[i] += count[i - 1];
    }
    for (int i = n - 1; i >= 0; i--) {
        int digit = (arr[i].balance / exp) % 10;
        output[count[digit] - 1] = arr[i];
        count[digit]--;
    }
    for (int i = 0; i < n; i++) {
        arr[i] = output[i];
    }
    delete[] output;
}

void radixSortAccounts(Account* arr, int n) {
    if (n <= 1) return;
    int maxBalance = arr[0].balance;
    for (int i = 1; i < n; i++) {
        if (arr[i].balance > maxBalance) {
            maxBalance = arr[i].balance;
        }
    }
    for (int exp = 1; maxBalance / exp > 0; exp *= 10) {
        countSortAccounts(arr, n, exp);
    }
}
```

### 3. Static HTML Presenter Export
The program dynamically writes `report.html`. The generator renders clean HTML markup:
```cpp
void generateHTMLReport(const AccountList& accountList, const TransactionList& txList, const char* filename) {
    std::ofstream html(filename);
    // ... Calculates stats ...
    // ... Sorts copy lists using radixSortAccounts and radixSortTransactions ...
    html << "<!DOCTYPE html>\n<html>\n<head><title>Apex Ledger</title></head>\n";
    html << "<body style=\"font-family: Arial; background-color: #f4f6f9; padding: 20px;\">\n";
    // ... Generates tables with CSS-like inline presentability attributes ...
    html << "</body>\n</html>";
}
```

---

## 6. Output & Verification

### Sample Console Interface
Upon running, the C++ program boots up a pre-populated simulation log and launches an interactive command-line banking terminal:
```text
--- PRE-POPULATING BANK LEDGER SIMULATION ---
[SUCCESS] Account created for Alice Smith (ID: 1001) with initial balance of $5000.00.
[SUCCESS] Account created for Bob Miller (ID: 1002) with initial balance of $1200.00.
[SUCCESS] Account created for Charlie Davis (ID: 1003) with initial balance of $8500.00.
[SUCCESS] Account created for Diana Prince (ID: 1004) with initial balance of $450.00.
[SUCCESS] Account created for Ethan Hunt (ID: 1005) with initial balance of $25000.00.
[SUCCESS] Deposited $1000.00 to Account ID: 1001. New Balance: $6000.00.
[SUCCESS] Withdrew $300.00 from Account ID: 1002. New Balance: $900.00.
[SUCCESS] Transferred $2500.00 from Account 1003 to Account 1004.
[SUCCESS] Transferred $1500.00 from Account 1005 to Account 1001.
[SUCCESS] Deposited $750.00 to Account ID: 1004. New Balance: $3700.00.
[SUCCESS] Withdrew $5000.00 from Account ID: 1005. New Balance: $18500.00.
[SUCCESS] Transferred $800.00 from Account 1001 to Account 1002.
[SUCCESS] Transferred $1100.00 from Account 1002 to Account 1003.
--- LEDGER PRE-POPULATION COMPLETE ---

============================================
         APEX CORE BANKING SUITE            
============================================
 1. Create New Customer Account
 2. Perform Deposit
 3. Perform Withdrawal
 4. Perform Transfer
 5. Display Accounts (Console - Chronological)
 6. Display Accounts (Console - Radix Sorted by Balance)
 7. Display Transactions (Console - Chronological)
 8. Display Transactions (Console - Radix Sorted by Value)
 9. Export State to HTML Statement Report
 0. Save & Exit Program
============================================
```

### Visual HTML Presentability
By running choice `9` or exiting the program, the system exports [report.html](file:///c:/Users/Admin/Documents/aa/1%20(14)/report.html). It displays:
1. **Key Performance Indicators (KPIs)**: Total Deposits (Assets Under Management), Active Accounts, and Audited Transactions.
2. **Customer Ledger Table**: Ranked dynamically by account balance using Radix Sort.
3. **Audit Ledger Table**: Displays all chronological transactions sorted descending by amount value, highlighting high-value auditing records (transactions $\ge \$500.00$ are colored light red for regulatory review).

---

## 7. Conclusion
This project successfully demonstrates the foundational operations of commercial banking systems without the overhead of heavy software frameworks, databases, or libraries. By implementing custom dynamically resizable structs, we gained granular control over raw memory, ensuring minimal allocation overhead. 

Integrating a custom Least Significant Digit (LSD) Radix Sort highlighted the power of non-comparative sorting for transaction ledgers and customer balances, performing audits in highly-efficient linear time $O(n)$ instead of $O(n \log n)$. The resulting system highlights that clean code, minimal dependencies, and proper algorithmic planning can build a high-performance banking transaction core that easily exports clean HTML data summaries for customer statement presentation.

---

## 8. References
1. Knuth, Donald E. *The Art of Computer Programming, Volume 3: Sorting and Searching*. Addison-Wesley Professional, 1997. (Section 5.2.5: Radix Sorting).
2. Cormen, Thomas H., Leiserson, Charles E., Rivest, Ronald L., and Stein, Clifford. *Introduction to Algorithms*. MIT Press, 2022. (Chapter 8: Sorting in Linear Time).
3. Tanenbaum, Andrew S. *Structured Computer Organization*. Pearson, 2016. (Ledger data layouts and raw memory management paradigms).
4. Fowler, Martin. *Analysis Patterns: Reusable Object Models*. Addison-Wesley Professional, 1996. (Account and Transaction ledger structures for financial engineering).
