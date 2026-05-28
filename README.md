# Apex Ledger: Core Banking Ledger Simulation using Radix Sort and Pure C Custom Structures

A complete Data Structures and Algorithmic project exploring the fundamentals of **How Banking Systems Work**. Built entirely in **pure C** (using standard headers, custom pointer-based dynamic array structures, and low-level memory allocations with `malloc`/`realloc`), the system features an implementation of a stable Least Significant Digit (LSD) **Radix Sort** to perform linear-time account balance audits and high-value transaction log tracing directly in the terminal interface.

---

## 1. Abstract
Modern banking systems process large volumes of transactional data requiring low-latency storage, auditing, and threat detection. In-memory sorting of these data pools forms the basis for liquidity checks and Anti-Money Laundering (AML) transaction auditing. 

This project implements a simulated banking ledger entirely in standard C, rejecting external databases, high-level languages, or the C++ Standard Template Library (STL) to focus on raw memory optimization. Using custom pointer-based structures (`AccountList` and `TransactionList`), our engine logs deposits, withdrawals, and account-to-account transfers. The system employs a stable Least Significant Digit (LSD) **Radix Sort** to sort transactions and customer balances in linear time $O(d \cdot (n + k))$ rather than the slower $O(n \log n)$ of comparison-based sorting algorithms. Ledgers and sorted audit records are displayed in clean command-line tables, illustrating core financial ledger mechanics with absolute dependency minimalism.

---

## 2. Introduction
At the core of every financial institution sits the **Core Banking System**, managing the primary ledger of assets and liabilities.

### Key Concepts in Financial Ledgers
1. **Ledger Immutability**: Bank ledgers operate as append-only logs. Transactions are never deleted or updated. If a correction is required, a new balancing ledger entry is logged.
2. **Double-Entry Bookkeeping**: Value is conserved. A transfer debits one account and credits another, keeping the net system assets in exact balance.
3. **Transaction Logging**: Operations are ordered sequentially to prevent race conditions (such as double-spending) and enforce strict balance constraints (preventing unauthorized overdrafts).
4. **Compliance Audits**: Financial regulatory frameworks mandate real-time sorting and auditing of data:
   - **Depositor Ranking**: Sorting all active accounts by balance to evaluate liquidity pools and identify key asset-holding customers.
   - **High-Value Transaction Audits**: Sorting the transaction ledger by amount to scan for large transfers that cross anti-money laundering (AML) regulatory thresholds.

---

## 3. Proposed Work
To model this architecture in a highly efficient C runtime, we implement a modular structural engine:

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
|                      Pure C Custom Ledgers                        |
|   - AccountList (Dynamic Struct Pointer Array via malloc)         |
|   - TransactionList (Dynamic Struct Pointer Array via malloc)     |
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
|                        Terminal Presentability                    |
|   - Outputs formatted text tables directly to stdout              |
+-------------------------------------------------------------------+
```

### Pure C Memory Model
Instead of using container libraries, we implement a custom dynamically sizing contiguous array system:
- `struct Account`: Holds customer metadata and the current balance represented in **integer cents** (e.g. `$100.50` is stored as `10050`) to avoid floating-point rounding errors and enable integer Radix Sort operations.
- `struct Transaction`: Represents an atomic ledger log storing source/destination IDs, transaction type (Deposit, Withdrawal, or Transfer), absolute values in cents, and automated timestamps.
- `struct AccountList` and `struct TransactionList`: Contiguous blocks of memory dynamically resized using `malloc` and `realloc` to achieve linear expansion capabilities.

---

## 4. Algorithm
Traditional sorting algorithms (such as Quick Sort or Merge Sort) rely on comparisons, yielding a lower-bound time complexity of $O(n \log n)$. Since bank balances and transfer amounts are represented as integer cents, we bypass comparison limits using **LSD Radix Sort**.

### Radix Sort (Least Significant Digit - LSD)
Radix Sort sorts elements digit by digit, from the least significant digit (1s place) up to the most significant digit (10s, 100s, etc.). To keep the sorting stable (preserving the relative order of equal keys), **Counting Sort** is used as the intermediate subroutine.

#### Complexity Analysis
- **Time Complexity**: $O(d \cdot (n + k))$ where $n$ is the array size, $d$ is the number of digits in the maximum value, and $k$ is the base (radix) of representation (base 10, so $k=10$). Since digit length $d$ is tightly bounded for standard financial amounts, Radix Sort operates in **linear time $O(n)$**.
- **Space Complexity**: $O(n + k)$ auxiliary space required for intermediate counting sort buffers.

### Radix Sort C Pseudocode
```c
void countSort(int* array, int n, int exp) {
    int output[n];
    int count[10] = {0};
    
    for (int i = 0; i < n; i++)
        count[(array[i] / exp) % 10]++;
        
    for (int i = 1; i < 10; i++)
        count[i] += count[i - 1];
        
    for (int i = n - 1; i >= 0; i--) {
        output[count[(array[i] / exp) % 10] - 1] = array[i];
        count[(array[i] / exp) % 10]--;
    }
    
    for (int i = 0; i < n; i++)
        array[i] = output[i];
}

void radixSort(int* array, int n) {
    int maxVal = getMax(array, n);
    for (int exp = 1; maxVal / exp > 0; exp *= 10) {
        countSort(array, n, exp);
    }
}
```

---

## 5. Code Walkthrough
The implementation is in [`bank_system.c`](file:///c:/Users/Admin/Documents/aa/1%20(14)/bank_system.c).

### 1. Raw Dynamic Array List Expansion
Instead of C++ style abstractions, memory blocks are allocated and expanded using standard C pointers and `realloc`:
```c
struct AccountList {
    struct Account* data;
    int size;
    int capacity;
};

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
```

### 2. Custom LSD Radix Sort in C
```c
void countSortAccounts(struct Account* arr, int n, int exp) {
    struct Account* output = (struct Account*)malloc(n * sizeof(struct Account));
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
    free(output);
}
```

---

## 6. Output & Verification

Upon boot, the simulator sets up a mock bank state with five active users (Alice, Bob, Charlie, Diana, Ethan) and performs 8 transactions. Selecting options `6` and `8` displays sorted tables using **LSD Radix Sort**:

### Accounts Sorted Descending by Balance (Option 6)
```text
--- RADIX SORTED ACCOUNTS (BALANCES DESCENDING) ---
Rank   Account ID      Owner Name                    Balance
--------------------------------------------------------------------
#1     1005            Ethan Hunt                 $18500.00
#2     1003            Charlie Davis               $7100.00
#3     1001            Alice Smith                 $6700.00
#4     1004            Diana Prince                $3700.00
#5     1002            Bob Miller                   $600.00
```

### Transactions Sorted Descending by Size (Option 8)
```text
--- RADIX SORTED TRANSACTIONS (AMOUNT DESCENDING) ---
Rank   Tx ID      Type         Source       Dest         Timestamp              Amount
----------------------------------------------------------------------------------------------
#1     TX-10006   WITHDRAWAL   ACC-10005    EXTERNAL     2026-05-28 23:45:00  $5000.00
#2     TX-10003   TRANSFER     ACC-10003    ACC-10004    2026-05-28 23:45:00  $2500.00
#3     TX-10004   TRANSFER     ACC-10005    ACC-10001    2026-05-28 23:45:00  $1500.00
#4     TX-10008   TRANSFER     ACC-10002    ACC-10003    2026-05-28 23:45:00  $1100.00
#5     TX-10001   DEPOSIT      EXTERNAL     ACC-10001    2026-05-28 23:45:00  $1000.00
#6     TX-10007   TRANSFER     ACC-10001    ACC-10002    2026-05-28 23:45:00   $800.00
#7     TX-10005   DEPOSIT      EXTERNAL     ACC-10004    2026-05-28 23:45:00   $750.00
#8     TX-10002   WITHDRAWAL   ACC-10002    EXTERNAL     2026-05-28 23:45:00   $300.00
```

---

## 7. How to Install C Compiler (GCC) on Windows

To run the interactive simulator, you need a C compiler installed. The modern, recommended way to set up the **GNU Compiler Collection (GCC / G++)** on Windows is through **MSYS2**.

### Step 1: Download and Run MSYS2 Installer
1. Open your browser and navigate to the official website: [msys2.org](https://www.msys2.org/)
2. Download the installer executable (usually named `msys2-x86_64-XXXXXXXX.exe`).
3. Run the installer and follow the wizard instructions. It is highly recommended to keep the default installation folder (`C:\msys2`).

### Step 2: Install the GCC Compiler Suite
Once the MSYS2 installation finishes, it will open an MSYS2 terminal (a purple console shell). 
1. In the terminal window, run the following command to update the package manager database:
   ```bash
   pacman -Syu
   ```
   *Note: If the terminal prompts you to close it to complete the update, close it and re-open the "MSYS2 UCRT64" shell from your Windows Start Menu.*

2. Run the command to install the MinGW-w64 toolchain (which contains GCC, GDB debugger, and Make tools):
   ```bash
   pacman -S --needed base-devel mingw-w64-ucrt-x86_64-toolchain
   ```
3. When prompted to select packages, press `Enter` to install **all** packages in the toolchain group.
4. When prompted with `y/n` to proceed with the installation, type `y` and press `Enter`. Wait for the installation to finish.

### Step 3: Add the Compiler to Windows System Environment Variables (PATH)
To make the `gcc` command accessible in standard Windows command shells (PowerShell, Command Prompt, VS Code Terminal):
1. Press the **Windows Key** on your keyboard, type `env`, and select **Edit the system environment variables**.
2. In the System Properties window, click the **Environment Variables...** button at the bottom.
3. In the "System variables" panel (bottom panel), find the variable named **`Path`**, select it, and click **Edit...**.
4. Click **New** on the right side, and paste the path to the MinGW binary folder (depending on what environment you installed, UCRT64 is modern standard):
   ```text
   C:\msys2\ucrt64\bin
   ```
5. Click **OK** on all three open windows to save your changes.

### Step 4: Verify the Installation
1. Open a **new** PowerShell or Command Prompt window (it must be a new window to load the updated Environment Variables).
2. Run the following command:
   ```powershell
   gcc --version
   ```
3. If the installation was successful, it will display GCC version information, e.g.:
   `gcc.exe (Rev3, Built by MSYS2 project) 13.2.0`

### Step 5: Compile and Run the Project
Once GCC is installed, compile and run this banking project in your shell:
```bash
# 1. Navigate to the project workspace
cd "c:\Users\Admin\Documents\aa\1 (14)"

# 2. Compile the C code
gcc -O3 bank_system.c -o bank_system.exe

# 3. Execute the simulation
.\bank_system.exe
```

---

## 8. References
1. Knuth, Donald E. *The Art of Computer Programming, Volume 3: Sorting and Searching*. Section 5.2.5: Radix Sorting.
2. Cormen, Thomas H., Leiserson, Charles E., Rivest, Ronald L., and Stein, Clifford. *Introduction to Algorithms*. Chapter 8: Sorting in Linear Time.
3. Kernighan, Brian W. and Ritchie, Dennis M. *The C Programming Language*. Prentice Hall (Dynamic pointer layouts and string manipulations).
