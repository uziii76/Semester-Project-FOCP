#include <iostream>
#include<string>
#include <cctype>
#include <ctime>
#include <cstdlib>
#include <fstream>   // NEW: file handling (data persistence)

using namespace std;

struct Wallet {
    string ownerName;
    unsigned long long publicKey;
    unsigned long long privateKey;
    unsigned long long address;
    double balance;
};
struct Transaction {
    int id;
    unsigned long long senderAddress;
    unsigned long long receiverAddress;
    double amount;
    double fee;
    long long timestamp;
    unsigned long long signature;
    int status;
};
struct Block {
    int index;
    long long timestamp;
    unsigned long long previousHash;
    unsigned long long merkleRoot;
    int nonce;
    int difficulty;
    Transaction* transactions;
    int transactionCount;
    unsigned long long hash;
    Block* next;
};
struct Blockchain {
    Block* genesis;
    Block* latestBlock;
    int chainLength;
    int difficulty;
    double miningReward;
};
struct Mempool {
    Transaction* pendingTransactions;
    int count;
    int maximumSize;
};

// ===================== NEW: ESCROW (Smart Rule #1) =====================
// One escrow order = Student pays (food + delivery fee). Money is taken from the
// student's available balance and HELD. Only after the student explicitly confirms
// delivery is it released: food amount -> Food Outlet, delivery fee -> Delivery Partner.
struct EscrowOrder {
    int id;
    unsigned long long studentAddress;
    unsigned long long outletAddress;
    unsigned long long deliveryAddress;
    double foodAmount;
    double deliveryFee;
    long long timestamp;
    int state;              // 0 held, 1 released, 2 refunded
};
struct EscrowBook {
    EscrowOrder* orders;
    int count;
    int maximumSize;
    int nextId;
    int rejectedCount;      // escrow orders rejected by validation
};
const int ESCROW_HELD = 0;
const int ESCROW_RELEASED = 1;
const int ESCROW_REFUNDED = 2;
// ========================================================================

unsigned long long hashString(const string& input);
bool createWallet(Wallet wallets[], int&, int, string&, int);
bool readInt(int&);
bool readULL(unsigned long long&);
bool readDouble(double& value);
int findWalletByName(Wallet wallets[], int&, string);
int findWalletByAddress(Wallet wallets[], int&, unsigned long long);
void showWallet(Wallet wallets[], int&);
void showMenu();
bool validateTransaction(Wallet wallets[], const Transaction& t, int, string&);
void handleCreateTransaction(Wallet wallets[], int, int&, Mempool&);
void initMempool(Mempool& m, int);
bool addToMempool(Mempool& m, const Transaction& t);
void showMempool(const Mempool& m);
void freeMempool(Mempool& m);
string statusToText(int status);
const int PENDING = 0;
const int CONFIRMED = 1;
const int REJECTED = 2;

// ---------------- NEW function declarations ----------------
void initEscrowBook(EscrowBook& b, int maxSize);
void freeEscrowBook(EscrowBook& b);
string escrowStateToText(int state);
int findEscrowById(const EscrowBook& b, int id);
void handleCreateEscrow(Wallet wallets[], int walletCount, EscrowBook& book);
void handleConfirmDelivery(Wallet wallets[], int walletCount, EscrowBook& book);
void handleRefundEscrow(Wallet wallets[], int walletCount, EscrowBook& book);
void showEscrowOrders(const EscrowBook& b);
void showExplorer(Wallet wallets[], int walletCount, const Mempool& m, const EscrowBook& b);
void showStatistics(Wallet wallets[], int walletCount, const Mempool& m, const EscrowBook& b);
bool saveData(const string& file, Wallet wallets[], int walletCount, const Mempool& m, int nextTransactionId, const EscrowBook& b);
bool loadData(const string& file, Wallet wallets[], int maxWallet, int& walletCount, Mempool& m, int& nextTransactionId, EscrowBook& b);

int main()
{
    srand(time(0));
    int choice = -1;
    const int maxWallet = 100;
    Wallet wallets[maxWallet];
    int walletCount = 0;
    int startBalance = 0;
    string name;
    int found;
    string findName;
    unsigned long long findAddress;
    int nextTransactionId = 1;
    Mempool mempool;
    const int maxMempool = 50;
    initMempool(mempool, maxMempool);

    // NEW: escrow storage and data file name
    EscrowBook escrowBook;
    const int maxEscrow = 100;
    initEscrowBook(escrowBook, maxEscrow);
    const string dataFile = "campusbite_data.txt";

    do {
        showMenu();
        if (!readInt(choice)) {
            cout << "Please enter a number." << endl;
            continue;
        }

        switch (choice) {
        case 1:
            cout << "Enter Name: ";
            getline(cin, name);
            cout << "Starting Balance: ";
            while (!readInt(startBalance)) {
                cout << "Enter a valid non-negative whole number: ";
            }

            createWallet(wallets, walletCount, maxWallet, name, startBalance);
            break;
        case 2:
            cout << "Enter name of the wallet to search: ";
            getline(cin, findName);
            found = findWalletByName(wallets, walletCount, findName);
            if (found == -1) {
                cout << "Wallet not found" << endl;
            }
            else {
                cout << "Wallet found!" << endl;
                cout << "Name: " << wallets[found].ownerName << " | Address: " << wallets[found].address << " | Balance: " << wallets[found].balance << endl;
            }

            break;
        case 3:
            cout << "Enter Address of the wallet to search: ";
            if (!readULL(findAddress)) {
                cout << "Please enter valid address." << endl;
                break;
            }
            found = findWalletByAddress(wallets, walletCount, findAddress);
            if (found == -1) {
                cout << "Wallet not found" << endl;
            }
            else {
                cout << "Wallet found!" << endl;
                cout << "Name: " << wallets[found].ownerName << " | Address: " << wallets[found].address << " | Balance: " << wallets[found].balance << endl;
            }
            break;
        case 4:
            showWallet(wallets, walletCount);
            break;
        case 5:
            handleCreateTransaction(wallets, walletCount, nextTransactionId, mempool);
            break;
        case 6:
            showMempool(mempool);
            break;
            // ---------------- NEW menu options ----------------
        case 7:
            handleCreateEscrow(wallets, walletCount, escrowBook);
            break;
        case 8:
            handleConfirmDelivery(wallets, walletCount, escrowBook);
            break;
        case 9:
            handleRefundEscrow(wallets, walletCount, escrowBook);
            break;
        case 10:
            showEscrowOrders(escrowBook);
            break;
        case 11:
            showExplorer(wallets, walletCount, mempool, escrowBook);
            break;
        case 12:
            showStatistics(wallets, walletCount, mempool, escrowBook);
            break;
        case 13:
            if (saveData(dataFile, wallets, walletCount, mempool, nextTransactionId, escrowBook))
                cout << "Data saved to " << dataFile << endl;
            else
                cout << "Could not save data." << endl;
            break;
        case 14:
            if (loadData(dataFile, wallets, maxWallet, walletCount, mempool, nextTransactionId, escrowBook))
                cout << "Data loaded from " << dataFile << endl;
            else
                cout << "Could not load data (file missing or invalid). Current data unchanged." << endl;
            break;
        case 0:
            cout << "Exiting Program.." << endl;
            break;
        default:
            cout << "Invalid Input!" << endl;
            break;
        }

    } while (choice != 0);

    freeMempool(mempool);
    freeEscrowBook(escrowBook);   // NEW: free escrow memory
    return 0;
}
unsigned long long hashString(const string& s) {
    unsigned long long h = 0;
    for (char c : s) h = h * 31 + c;
    return h;
}
void showMenu() {
    cout << "1. Create Wallet" << endl;
    cout << "2. Find Wallet by Name" << endl;
    cout << "3. Find Wallet by Address" << endl;
    cout << "4. Show Wallets" << endl;
    cout << "5. Create Transaction" << endl;
    cout << "6. Show Mempool" << endl;
    cout << "7. Create Escrow Order" << endl;          // NEW
    cout << "8. Confirm Delivery (Release Escrow)" << endl; // NEW
    cout << "9. Cancel Escrow Order (Refund)" << endl;      // NEW
    cout << "10. Show Escrow Orders" << endl;               // NEW
    cout << "11. Chain Explorer" << endl;                   // NEW
    cout << "12. Statistics Summary" << endl;               // NEW
    cout << "13. Save Data" << endl;                        // NEW
    cout << "14. Load Data" << endl;                        // NEW
    cout << "0. Exit" << endl;
    cout << "Enter your choice: ";

}
bool readInt(int& value) {
    string line;
    getline(cin, line);
    if (line.empty() || line.size() > 9) return false;
    for (int i = 0; i < line.size(); i++) {
        if (!isdigit(line[i])) return false;
    }
    value = stoi(line);
    return true;
}
bool readULL(unsigned long long& value) {
    string line;
    getline(cin, line);
    if (line.empty() || line.size() > 19) return false;
    for (int i = 0; i < line.size(); i++) {
        if (!isdigit(line[i])) return false;
    }
    value = stoull(line);
    return true;
}
bool readDouble(double& value) {
    string line;
    getline(cin, line);
    if (line.empty() || line.size() > 12) return false;

    int dotCount = 0;
    int digitCount = 0;
    for (int i = 0; i < line.size(); i++) {
        if (line[i] == '.') {
            dotCount++;
        }
        else if (isdigit(line[i])) {
            digitCount++;
        }
        else {
            return false;               // any other character
        }
    }
    if (dotCount > 1 || digitCount == 0) return false;

    value = stod(line);
    return true;
}
bool createWallet(Wallet wallets[], int& walletCount, int maximumSize, string& name, int startBalance) {
    if (walletCount >= maximumSize) {
        cout << "Total Limit Reached." << endl;
        return false;
    }
    if (name.empty()) {
        cout << "Name cannot be empty." << endl;
        return false;
    }
    if (findWalletByName(wallets, walletCount, name) != -1) {
        cout << "Wallet Already Exists." << endl;
        return false;
    }
    Wallet w;

    w.ownerName = name;
    w.privateKey = rand() % 20;
    w.publicKey = w.privateKey * 3;
    w.address = 1000 + walletCount; //hash
    w.balance = startBalance;
    wallets[walletCount++] = w;
    cout << "Wallet Created Successfully." << endl;
    return true;
}
int findWalletByName(Wallet wallets[], int& count, string name) {
    if (count > 0) {
        for (int i = 0; i < count; i++) {
            if (wallets[i].ownerName == name) {
                return i;
            }

        }
        return -1;

    }
    return -1;
}

int findWalletByAddress(Wallet wallets[], int& count, unsigned long long address) {

    if (count > 0) {
        for (int i = 0; i < count; i++) {
            if (wallets[i].address == address) {
                return i;
            }

        }
        return -1;

    }
    return -1;
}
void showWallet(Wallet wallets[], int& count) {
    if (count <= 0) {
        cout << "No wallets found!" << endl;
    }
    if (count > 0) {
        cout << count << " Wallets found" << endl;
        for (int i = 0; i < count; i++) {
            cout << "Wallet " << i + 1 << " | Name: " << wallets[i].ownerName << " | Address: " << wallets[i].address << " | Balance: " << wallets[i].balance << endl;
        }

    }
}
bool validateTransaction(Wallet wallets[], const Transaction& t, int walletCount, string& out) {
    bool validate = true;
    int s = findWalletByAddress(wallets, walletCount, t.senderAddress);
    int r = findWalletByAddress(wallets, walletCount, t.receiverAddress);
    if (t.amount <= 0.0) {
        out = "Amount must be greater than zero!";
        validate = false;
    }
    else if (t.fee < 0.0) {
        out = "Fee is negative!";
        validate = false;
    }
    else if (s == -1) {
        out = "Sender NOT found!";
        validate = false;
    }
    else if (r == -1) {
        out = "Receiver NOT found!";
        validate = false;
    }
    else if (r == s) {
        out = "Sender and Receiver are same";
        validate = false;
    }
    else if (wallets[s].balance < (t.fee + t.amount)) {
        out = "Insufficient Balance!";
        validate = false;
    }
    else {
        validate = true;
    }
    return validate;
}
void handleCreateTransaction(Wallet wallets[], int walletCount, int& id, Mempool& mempool) {
    unsigned long long senderAddress;
    unsigned long long receiverAddress;
    double amount, fee;
    string out = "";
    cout << "Enter Senders's address: ";
    while (!readULL(senderAddress)) {
        cout << "Please enter valid address." << endl;
    }
    cout << "Enter Receiver's address: ";
    while (!readULL(receiverAddress)) {
        cout << "Please enter valid address." << endl;
    }
    cout << "Enter Amount: ";
    while (!readDouble(amount)) {
        cout << "Enter a valid non-negative number: ";
    }
    cout << "Enter Fee: ";
    while (!readDouble(fee)) {
        cout << "Enter a valid non-negative number: ";
    }
    Transaction t;
    t.id = id++;

    t.senderAddress = senderAddress;
    t.receiverAddress = receiverAddress;
    t.amount = amount;
    t.fee = fee;
    t.timestamp = time(0);
    t.signature = 0;   // TODO: replace with signData(...) when the signature code is ready
    t.status = PENDING; //(0 pending, 1 confirmed, 2 rejected):

    if (!(validateTransaction(wallets, t, walletCount, out))) {
        t.status = REJECTED;
        cout << "Transaction rejected: " << out << endl;
        return;
    }
    if (!addToMempool(mempool, t)) {
        t.status = REJECTED;
        cout << "Mempool is full. Transaction rejected." << endl;
        return;
    }
    cout << "Transaction queued." << endl;




}
void initMempool(Mempool& m, int maxSize) {
    m.count = 0;
    m.pendingTransactions = new Transaction[maxSize];
    m.maximumSize = maxSize;
}
bool addToMempool(Mempool& m, const Transaction& t) {
    if (m.count >= m.maximumSize) {
        return false;
    }
    m.pendingTransactions[m.count] = t;
    m.count++;
    return true;

}
void showMempool(const Mempool& m) {
    if (m.count == 0) {
        cout << "Mempool is empty" << endl;
    }
    else {
        cout << "Mempool contains " << m.count << " Transactions." << endl;
        for (int i = 0; i < m.count; i++) {
            cout << "ID: " << m.pendingTransactions[i].id << " | Sender Address: " << m.pendingTransactions[i].senderAddress << " | Receivers Address: " << m.pendingTransactions[i].receiverAddress;
            cout << " | Amount : " << m.pendingTransactions[i].amount << " | Fee: " << m.pendingTransactions[i].fee << " | Status: " << statusToText(m.pendingTransactions[i].status);
            cout << endl;
        }

    }
}
void freeMempool(Mempool& m) {
    delete[] m.pendingTransactions;
    m.pendingTransactions = nullptr;
    m.count = 0;

}
string statusToText(int status) {
    if (status == PENDING)   return "Pending";
    if (status == CONFIRMED) return "Confirmed";
    if (status == REJECTED)  return "Rejected";
    return "Unknown";
}

// =====================================================================
//                         NEW CODE STARTS HERE
// =====================================================================

// ---------------------------- ESCROW ----------------------------------
void initEscrowBook(EscrowBook& b, int maxSize) {
    b.orders = new EscrowOrder[maxSize];
    b.count = 0;
    b.maximumSize = maxSize;
    b.nextId = 1;
    b.rejectedCount = 0;
}
void freeEscrowBook(EscrowBook& b) {
    delete[] b.orders;
    b.orders = nullptr;
    b.count = 0;
}
string escrowStateToText(int state) {
    if (state == ESCROW_HELD)     return "Held in Escrow";
    if (state == ESCROW_RELEASED) return "Released";
    if (state == ESCROW_REFUNDED) return "Refunded";
    return "Unknown";
}
int findEscrowById(const EscrowBook& b, int id) {
    for (int i = 0; i < b.count; i++) {
        if (b.orders[i].id == id) return i;
    }
    return -1;
}
void handleCreateEscrow(Wallet wallets[], int walletCount, EscrowBook& book) {
    unsigned long long studentAddr, outletAddr, deliveryAddr;
    double food, deliveryFee;

    cout << "Enter Student's address (payer): ";
    while (!readULL(studentAddr)) {
        cout << "Please enter valid address." << endl;
    }
    cout << "Enter Food Outlet's address: ";
    while (!readULL(outletAddr)) {
        cout << "Please enter valid address." << endl;
    }
    cout << "Enter Delivery Partner's address: ";
    while (!readULL(deliveryAddr)) {
        cout << "Please enter valid address." << endl;
    }
    cout << "Enter Food Amount: ";
    while (!readDouble(food)) {
        cout << "Enter a valid non-negative number: ";
    }
    cout << "Enter Delivery Fee: ";
    while (!readDouble(deliveryFee)) {
        cout << "Enter a valid non-negative number: ";
    }

    int s = findWalletByAddress(wallets, walletCount, studentAddr);
    int o = findWalletByAddress(wallets, walletCount, outletAddr);
    int d = findWalletByAddress(wallets, walletCount, deliveryAddr);
    string reason = "";

    if (food <= 0.0)                          reason = "Food amount must be greater than zero!";
    else if (s == -1)                         reason = "Student wallet NOT found!";
    else if (o == -1)                         reason = "Food Outlet wallet NOT found!";
    else if (d == -1)                         reason = "Delivery Partner wallet NOT found!";
    else if (s == o || s == d || o == d)      reason = "Student, Outlet and Delivery Partner must be three different wallets!";
    else if (wallets[s].balance < food + deliveryFee) reason = "Insufficient Balance!";
    else if (book.count >= book.maximumSize)  reason = "Escrow book is full!";

    if (reason != "") {
        book.rejectedCount++;
        cout << "Escrow order rejected: " << reason << endl;
        return;
    }

    // Reserve funds: take them out of the student's available balance and hold them.
    wallets[s].balance -= (food + deliveryFee);

    EscrowOrder e;
    e.id = book.nextId++;
    e.studentAddress = studentAddr;
    e.outletAddress = outletAddr;
    e.deliveryAddress = deliveryAddr;
    e.foodAmount = food;
    e.deliveryFee = deliveryFee;
    e.timestamp = time(0);
    e.state = ESCROW_HELD;
    book.orders[book.count++] = e;

    cout << "Escrow order #" << e.id << " created. " << (food + deliveryFee)
        << " reserved from " << wallets[s].ownerName << "'s balance and held until delivery is confirmed." << endl;
}
void handleConfirmDelivery(Wallet wallets[], int walletCount, EscrowBook& book) {
    int id;
    cout << "Enter Escrow Order ID: ";
    if (!readInt(id)) {
        cout << "Please enter a valid ID." << endl;
        return;
    }
    int idx = findEscrowById(book, id);
    if (idx == -1) {
        cout << "Escrow order not found." << endl;
        return;
    }
    EscrowOrder& e = book.orders[idx];
    if (e.state != ESCROW_HELD) {
        cout << "This order is already " << escrowStateToText(e.state) << "." << endl;
        return;
    }
    int s = findWalletByAddress(wallets, walletCount, e.studentAddress);
    int o = findWalletByAddress(wallets, walletCount, e.outletAddress);
    int d = findWalletByAddress(wallets, walletCount, e.deliveryAddress);
    if (s == -1 || o == -1 || d == -1) {
        cout << "One of the wallets in this order no longer exists." << endl;
        return;
    }

    int answer;
    cout << wallets[s].ownerName << ", did you receive your order? (1 = Yes, 0 = No): ";
    while (!readInt(answer) || (answer != 0 && answer != 1)) {
        cout << "Enter 1 for Yes or 0 for No: ";
    }
    if (answer == 0) {
        cout << "Delivery NOT confirmed. Funds remain held in escrow." << endl;
        return;
    }

    // Explicit customer confirmation received -> release payment
    wallets[o].balance += e.foodAmount;
    wallets[d].balance += e.deliveryFee;
    e.state = ESCROW_RELEASED;
    cout << "Delivery confirmed. " << e.foodAmount << " released to " << wallets[o].ownerName
        << " (Food Outlet) and " << e.deliveryFee << " released to " << wallets[d].ownerName
        << " (Delivery Partner)." << endl;
}
void handleRefundEscrow(Wallet wallets[], int walletCount, EscrowBook& book) {
    int id;
    cout << "Enter Escrow Order ID to cancel: ";
    if (!readInt(id)) {
        cout << "Please enter a valid ID." << endl;
        return;
    }
    int idx = findEscrowById(book, id);
    if (idx == -1) {
        cout << "Escrow order not found." << endl;
        return;
    }
    EscrowOrder& e = book.orders[idx];
    if (e.state != ESCROW_HELD) {
        cout << "Only held orders can be cancelled. This order is " << escrowStateToText(e.state) << "." << endl;
        return;
    }
    int s = findWalletByAddress(wallets, walletCount, e.studentAddress);
    if (s == -1) {
        cout << "Student wallet no longer exists." << endl;
        return;
    }
    wallets[s].balance += (e.foodAmount + e.deliveryFee);
    e.state = ESCROW_REFUNDED;
    cout << "Order #" << e.id << " cancelled. " << (e.foodAmount + e.deliveryFee)
        << " refunded to " << wallets[s].ownerName << "." << endl;
}
void showEscrowOrders(const EscrowBook& b) {
    if (b.count == 0) {
        cout << "No escrow orders." << endl;
        return;
    }
    cout << b.count << " Escrow Orders" << endl;
    for (int i = 0; i < b.count; i++) {
        const EscrowOrder& e = b.orders[i];
        cout << "Order #" << e.id << " | Student: " << e.studentAddress
            << " | Outlet: " << e.outletAddress << " | Delivery: " << e.deliveryAddress
            << " | Food: " << e.foodAmount << " | Delivery Fee: " << e.deliveryFee
            << " | Total: " << (e.foodAmount + e.deliveryFee)
            << " | Status: " << escrowStateToText(e.state) << endl;
    }
}

// ------------------------- CHAIN / DATA EXPLORER ----------------------
void showExplorer(Wallet wallets[], int walletCount, const Mempool& m, const EscrowBook& b) {
    int choice = -1;
    do {
        cout << endl << "--- Explorer ---" << endl;
        cout << "1. Wallet Balances" << endl;
        cout << "2. Pending Transactions (Mempool)" << endl;
        cout << "3. Escrow Orders" << endl;
        cout << "4. Transaction History of a Wallet" << endl;
        cout << "0. Back" << endl;
        cout << "Enter your choice: ";
        if (!readInt(choice)) {
            cout << "Please enter a number." << endl;
            choice = -1;
            continue;
        }
        switch (choice) {
        case 1:
            showWallet(wallets, walletCount);
            break;
        case 2:
            showMempool(m);
            break;
        case 3:
            showEscrowOrders(b);
            break;
        case 4: {
            unsigned long long addr;
            cout << "Enter wallet address: ";
            if (!readULL(addr)) {
                cout << "Please enter valid address." << endl;
                break;
            }
            int w = findWalletByAddress(wallets, walletCount, addr);
            if (w == -1) {
                cout << "Wallet not found" << endl;
                break;
            }
            cout << "History for " << wallets[w].ownerName << " (Balance: " << wallets[w].balance << ")" << endl;
            int shown = 0;
            for (int i = 0; i < m.count; i++) {
                const Transaction& t = m.pendingTransactions[i];
                if (t.senderAddress == addr || t.receiverAddress == addr) {
                    cout << "TX #" << t.id << " | " << t.senderAddress << " -> " << t.receiverAddress
                        << " | Amount: " << t.amount << " | Fee: " << t.fee
                        << " | Status: " << statusToText(t.status) << endl;
                    shown++;
                }
            }
            for (int i = 0; i < b.count; i++) {
                const EscrowOrder& e = b.orders[i];
                if (e.studentAddress == addr || e.outletAddress == addr || e.deliveryAddress == addr) {
                    string role = (e.studentAddress == addr) ? "Student" : (e.outletAddress == addr ? "Food Outlet" : "Delivery Partner");
                    cout << "Escrow #" << e.id << " | Role: " << role
                        << " | Food: " << e.foodAmount << " | Delivery Fee: " << e.deliveryFee
                        << " | Status: " << escrowStateToText(e.state) << endl;
                    shown++;
                }
            }
            if (shown == 0) cout << "No transactions found for this wallet." << endl;
            break;
        }
        case 0:
            break;
        default:
            cout << "Invalid Input!" << endl;
            break;
        }
    } while (choice != 0);
}

// ------------------------------ STATISTICS ----------------------------
void showStatistics(Wallet wallets[], int walletCount, const Mempool& m, const EscrowBook& b) {
    cout << endl << "===== Statistics Summary =====" << endl;
    cout << "Total wallets: " << walletCount << endl;

    double totalAvailable = 0;
    int richest = -1;
    for (int i = 0; i < walletCount; i++) {
        totalAvailable += wallets[i].balance;
        if (richest == -1 || wallets[i].balance > wallets[richest].balance) richest = i;
    }
    cout << "Total available balance in wallets: " << totalAvailable << endl;
    if (richest != -1)
        cout << "Richest wallet: " << wallets[richest].ownerName << " (Address " << wallets[richest].address
        << ") with " << wallets[richest].balance << endl;
    else
        cout << "Richest wallet: none" << endl;

    double pendingAmount = 0, pendingFees = 0;
    for (int i = 0; i < m.count; i++) {
        pendingAmount += m.pendingTransactions[i].amount;
        pendingFees += m.pendingTransactions[i].fee;
    }
    cout << "Pending transactions in mempool: " << m.count << " / " << m.maximumSize << endl;
    cout << "Total pending amount: " << pendingAmount << " | Total pending fees: " << pendingFees << endl;

    int held = 0, released = 0, refunded = 0;
    double inEscrow = 0, foodPaid = 0, deliveryPaid = 0;
    for (int i = 0; i < b.count; i++) {
        const EscrowOrder& e = b.orders[i];
        if (e.state == ESCROW_HELD) { held++; inEscrow += e.foodAmount + e.deliveryFee; }
        else if (e.state == ESCROW_RELEASED) { released++; foodPaid += e.foodAmount; deliveryPaid += e.deliveryFee; }
        else if (e.state == ESCROW_REFUNDED) { refunded++; }
    }
    cout << "Escrow orders total: " << b.count << " (Held: " << held << ", Released: " << released
        << ", Refunded: " << refunded << ")" << endl;
    cout << "Funds currently held in escrow: " << inEscrow << endl;
    cout << "Paid out to Food Outlets: " << foodPaid << " | Paid out to Delivery Partners: " << deliveryPaid << endl;
    cout << "Rejected escrow orders: " << b.rejectedCount << endl;
    cout << "==============================" << endl;
}

// ------------------------------ PERSISTENCE ---------------------------
// File format (plain text, line based):
//   CAMPUSBITE_V1
//   <walletCount>
//   per wallet: <name line> / <privateKey publicKey address balance>
//   <mempoolCount> then per tx: id sender receiver amount fee timestamp signature status
//   <nextTransactionId>
//   <escrowCount> <nextEscrowId> <rejectedCount> then per order:
//       id student outlet delivery food fee timestamp state
bool saveData(const string& file, Wallet wallets[], int walletCount, const Mempool& m, int nextTransactionId, const EscrowBook& b) {
    ofstream out(file.c_str());
    if (!out) return false;
    out.precision(15);

    out << "CAMPUSBITE_V1" << endl;
    out << walletCount << endl;
    for (int i = 0; i < walletCount; i++) {
        out << wallets[i].ownerName << endl;
        out << wallets[i].privateKey << " " << wallets[i].publicKey << " "
            << wallets[i].address << " " << wallets[i].balance << endl;
    }
    out << m.count << endl;
    for (int i = 0; i < m.count; i++) {
        const Transaction& t = m.pendingTransactions[i];
        out << t.id << " " << t.senderAddress << " " << t.receiverAddress << " "
            << t.amount << " " << t.fee << " " << t.timestamp << " "
            << t.signature << " " << t.status << endl;
    }
    out << nextTransactionId << endl;
    out << b.count << " " << b.nextId << " " << b.rejectedCount << endl;
    for (int i = 0; i < b.count; i++) {
        const EscrowOrder& e = b.orders[i];
        out << e.id << " " << e.studentAddress << " " << e.outletAddress << " "
            << e.deliveryAddress << " " << e.foodAmount << " " << e.deliveryFee << " "
            << e.timestamp << " " << e.state << endl;
    }
    out.close();
    return !out.fail();
}
bool loadData(const string& file, Wallet wallets[], int maxWallet, int& walletCount, Mempool& m, int& nextTransactionId, EscrowBook& b) {
    ifstream in(file.c_str());
    if (!in) return false;

    string line;
    getline(in, line);
    if (line != "CAMPUSBITE_V1") return false;

    // Read everything into temporary storage first so a bad file never damages current data.
    Wallet* tmpW = new Wallet[maxWallet];
    Transaction* tmpT = new Transaction[m.maximumSize];
    EscrowOrder* tmpE = new EscrowOrder[b.maximumSize];
    int wc = 0, tc = 0, ec = 0, nextTx = 1, nextEsc = 1, rejected = 0;
    bool ok = true;

    if (!(in >> wc) || wc < 0 || wc > maxWallet) ok = false;
    getline(in, line);
    for (int i = 0; ok && i < wc; i++) {
        string name;
        getline(in, name);
        if (name.empty()) { ok = false; break; }
        tmpW[i].ownerName = name;
        if (!(in >> tmpW[i].privateKey >> tmpW[i].publicKey >> tmpW[i].address >> tmpW[i].balance)) ok = false;
        getline(in, line);
    }
    if (ok && (!(in >> tc) || tc < 0 || tc > m.maximumSize)) ok = false;
    for (int i = 0; ok && i < tc; i++) {
        Transaction& t = tmpT[i];
        if (!(in >> t.id >> t.senderAddress >> t.receiverAddress >> t.amount >> t.fee
            >> t.timestamp >> t.signature >> t.status)) ok = false;
        else if (t.status < PENDING || t.status > REJECTED) ok = false;
    }
    if (ok && !(in >> nextTx)) ok = false;
    if (ok && (!(in >> ec >> nextEsc >> rejected) || ec < 0 || ec > b.maximumSize)) ok = false;
    for (int i = 0; ok && i < ec; i++) {
        EscrowOrder& e = tmpE[i];
        if (!(in >> e.id >> e.studentAddress >> e.outletAddress >> e.deliveryAddress
            >> e.foodAmount >> e.deliveryFee >> e.timestamp >> e.state)) ok = false;
        else if (e.state < ESCROW_HELD || e.state > ESCROW_REFUNDED) ok = false;
    }

    if (ok) {
        for (int i = 0; i < wc; i++) wallets[i] = tmpW[i];
        walletCount = wc;
        for (int i = 0; i < tc; i++) m.pendingTransactions[i] = tmpT[i];
        m.count = tc;
        nextTransactionId = nextTx;
        for (int i = 0; i < ec; i++) b.orders[i] = tmpE[i];
        b.count = ec;
        b.nextId = nextEsc;
        b.rejectedCount = rejected;
    }

    delete[] tmpW;
    delete[] tmpT;
    delete[] tmpE;
    return ok;
}
// ------------------------- SESSION REPORT -----------------------------
// This section produces the "Statistics and Summary Report" from the project brief.
// It is shown automatically when the program exits (menu option 0) and on demand (option 15).

// Saves one rejected transaction / escrow order together with the reason it was rejected.
// Called from handleCreateTransaction and handleCreateEscrow at the moment of rejection.
/*
void logRejection(const string& source, int id, const string& reason){
    sessionStats.rejectedTotal++;                 // always count it
    if (sessionStats.rejectionCount < 200) {      // only store the reason while there is space
        RejectionRecord& r = sessionStats.rejections[sessionStats.rejectionCount++];
        r.source = source;
        r.id = id;
        r.reason = reason;
    }
}

// Mining hook: your mining function should call this once after each mined block so that
// blocks mined, hash attempts, mining time, fees collected and transactions mined are updated.
//   attempts = nonces tried, seconds = time taken, fees = total fees in the block,
//   txCount  = number of transactions in the block
void recordMinedBlock(unsigned long long attempts, double seconds, double fees, int txCount){
    sessionStats.blocksMined++;
    sessionStats.hashAttempts += attempts;
    sessionStats.totalMiningSeconds += seconds;
    sessionStats.totalFeesCollected += fees;
    sessionStats.transactionsMined += txCount;
}
*/

/*
// Prints the full end-of-session report.
void showSessionReport(Wallet wallets[], int walletCount, const Mempool& m, const EscrowBook& b){
    cout << endl << "########## SESSION SUMMARY REPORT ##########" << endl;

    // 1. Blocks mined (stays 0 until mining code calls recordMinedBlock)
    cout << "Blocks mined: " << sessionStats.blocksMined << endl;

    // 2. Total transactions: entered by the user, still waiting, mined, and rejected.
    //    rejectedTotal also contains rejected escrow orders, so those are subtracted here.
    cout << "Total transactions entered: " << sessionStats.transactionsSubmitted
         << " (Queued in mempool: " << m.count
         << ", Mined into blocks: " << sessionStats.transactionsMined
         << ", Rejected: " << (sessionStats.rejectedTotal - b.rejectedCount) << ")" << endl;
    cout << "Escrow orders entered: " << (b.count + b.rejectedCount)
         << " (Accepted: " << b.count << ", Rejected: " << b.rejectedCount << ")" << endl;

    // 3. Average mining time = total time / blocks mined (avoid dividing by zero)
    if (sessionStats.blocksMined > 0)
        cout << "Average mining time: " << (sessionStats.totalMiningSeconds / sessionStats.blocksMined) << " seconds" << endl;
    else
        cout << "Average mining time: N/A (no blocks mined)" << endl;

    // 4. Hash attempts and 5. total fees collected by miners
    cout << "Total hash attempts: " << sessionStats.hashAttempts << endl;
    cout << "Total fees collected (mined blocks): " << sessionStats.totalFeesCollected << endl;

    // 6. Rejected transactions with their reasons
    cout << "Rejected transactions with reasons: " << sessionStats.rejectedTotal << endl;
    if (sessionStats.rejectedTotal == 0) {
        cout << "  None" << endl;
    } else {
        for (int i = 0; i < sessionStats.rejectionCount; i++) {
            const RejectionRecord& r = sessionStats.rejections[i];
            cout << "  " << (i + 1) << ". " << r.source;
            if (r.id != 0) cout << " #" << r.id;     // escrow orders have no id at rejection time
            cout << " - " << r.reason << endl;
        }
        if (sessionStats.rejectedTotal > sessionStats.rejectionCount)
            cout << "  (" << (sessionStats.rejectedTotal - sessionStats.rejectionCount) << " more not listed)" << endl;
    }

    // 7. Richest wallet, balances and escrow totals come from showStatistics (option 12)
    showStatistics(wallets, walletCount, m, b);
}
*/


