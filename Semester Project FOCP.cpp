#include <iostream>
#include<string>
#include <cctype>
#include <ctime>
#include <cstdlib>
#include <fstream> 
#include <cstdio>
#include <sstream>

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


struct EscrowOrder {
    int id;
    unsigned long long studentAddress;
    unsigned long long outletAddress;
    unsigned long long deliveryAddress;
    double foodAmount;
    double deliveryFee;
    long long timestamp;
    int state;
};
struct EscrowBook {
    EscrowOrder* orders;
    int count;
    int maximumSize;
    int nextId;
    int rejectedCount;
};
const int ESCROW_HELD = 0;
const int ESCROW_RELEASED = 1;
const int ESCROW_REFUNDED = 2;


unsigned long long hashString(const string& input);
static const long long ID1 = 588839;
static const long long ID2 = 594915;
static const long long ID3 = 597972;
static const unsigned long long SEED1 = (ID1 * ID2) ^ (ID3 * 1000003ULL);
static const unsigned long long SEED2 = (ID1 + ID2 + ID3) * 0x9E3779B97F4A7C15ULL;
const unsigned long long ZERO_HASH = 0ULL;

static unsigned long long rotateLeft(unsigned long long, int);
unsigned long long hashString(const string&);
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
unsigned long long hashTransaction(const Transaction& t);
unsigned long long computeMerkleRoot(const Transaction* txs, int);
unsigned long long computeBlockHash(const Block& b);
bool meetsDifficulty(unsigned long long, int);
void mineBlock(Block* b, long&, double&);
void initChain(Blockchain& c, int, double = 10.0);
Block* addBlock(Blockchain& c, const Transaction* txs, int);
void freeChain(Blockchain& c);
bool verifyChain(const Blockchain& c);
void handleMineBlock(Blockchain& c, Mempool& m, Wallet wallets[], int);
void showBlockchain(const Blockchain& c);
unsigned long long signTransaction(const Transaction& t, unsigned long long privateKey);
bool verifySignature(const Transaction& t, unsigned long long publicKey);

const int PENDING = 0;
const int CONFIRMED = 1;
const int REJECTED = 2;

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
    const string dataFile = "campuseats_sample_data.csv";
    Blockchain chain;
    initChain(chain, 3);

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
            handleMineBlock(chain, mempool, wallets, walletCount);
            break;
        case 8:
            showBlockchain(chain);
            break;
        case 9:
            verifyChain(chain);
            break;
        case 10:
            handleCreateEscrow(wallets, walletCount, escrowBook);
            break;
        case 11:
            handleConfirmDelivery(wallets, walletCount, escrowBook);
            break;
        case 12:
            handleRefundEscrow(wallets, walletCount, escrowBook);
            break;
        case 13:
            showEscrowOrders(escrowBook);
            break;
        case 14:
            showExplorer(wallets, walletCount, mempool, escrowBook);
            break;
        case 15:
            showStatistics(wallets, walletCount, mempool, escrowBook);
            break;
        case 16:
            if (saveData(dataFile, wallets, walletCount, mempool, nextTransactionId, escrowBook))
                cout << "Data saved to " << dataFile << endl;
            else
                cout << "Could not save data." << endl;
            break;
        case 17:
            if (loadData(dataFile, wallets, maxWallet, walletCount, mempool, nextTransactionId, escrowBook))
                cout << "Data loaded from " << dataFile << " (" << walletCount << " wallets, "
                << mempool.count << " pending transactions, "
                << escrowBook.count << " escrow orders)" << endl;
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

    freeChain(chain);
    freeMempool(mempool);
    freeEscrowBook(escrowBook);   // NEW: free escrow memory
    return 0;
}
static unsigned long long rotateLeft(unsigned long long x, int r) {
    return (x << r) | (x >> (64 - r));
}

unsigned long long hashString(const string& input) {
    unsigned long long h1 = SEED1;
    unsigned long long h2 = SEED2;

    for (size_t i = 0; i < input.size(); i++) {
        h1 ^= (unsigned char)input[i];
        h1 *= 1099511628211ULL;
        h1 = rotateLeft(h1, 13);
        h2 += h1 ^ (h2 >> 7);
        h2 *= 0x9E3779B97F4A7C15ULL;
        h2 = rotateLeft(h2, 29);
    }

    unsigned long long r = h1 ^ rotateLeft(h2, 31);

    r ^= r >> 33;
    r *= 0xFF51AFD7ED558CCDULL;
    r ^= r >> 33;
    r *= 0xC4CEB9FE1A85EC53ULL;
    r ^= r >> 33;

    return r;
}
void showMenu() {
    cout << "\n--- BLOCKCHAIN MENU ---" << endl;
    cout << "1. Create Wallet" << endl;
    cout << "2. Find Wallet by Name" << endl;
    cout << "3. Find Wallet by Address" << endl;
    cout << "4. Show Wallets" << endl;
    cout << "5. Create Transaction" << endl;
    cout << "6. Show Mempool" << endl;
    cout << "7. Mine Block" << endl;
    cout << "8. Show Blockchain" << endl;
    cout << "9. Verify Blockchain" << endl;
    cout << "10. Create Escrow Order" << endl;
    cout << "11. Confirm Delivery (Release Escrow)" << endl;
    cout << "12. Cancel Escrow Order (Refund)" << endl;
    cout << "13. Show Escrow Orders" << endl;
    cout << "14. Chain Explorer" << endl;
    cout << "15. Statistics Summary" << endl;
    cout << "16. Save Data" << endl;
    cout << "17. Load Data" << endl;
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
    w.privateKey = 1000 + rand() % 9000;
    w.publicKey = w.privateKey * 3;
    w.address = hashString(to_string(w.publicKey)) % 1000000000000000000ULL;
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
    t.signature = 0;
    t.status = PENDING; //(0 pending, 1 confirmed, 2 rejected):

    if (!(validateTransaction(wallets, t, walletCount, out))) {
        t.status = REJECTED;
        cout << "Transaction rejected: " << out << endl;
        return;
    }
    int s = findWalletByAddress(wallets, walletCount, t.senderAddress);
    t.signature = signTransaction(t, wallets[s].privateKey);
    if (!verifySignature(t, wallets[s].publicKey)) {
        t.status = REJECTED;
        cout << "Transaction rejected: Invalid signature." << endl;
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
            cout << " | Signature: " << m.pendingTransactions[i].signature;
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


bool saveData(const string& file, Wallet wallets[], int walletCount, const Mempool& m, int nextTransactionId, const EscrowBook& b) {
    ofstream out(file.c_str());
    if (!out) return false;
    out.precision(15);

    out << "RecordType,ID_or_Role,Name_or_Notes,Col1,Col2,Col3,Col4,Col5,Col6,Col7" << endl;

    for (int i = 0; i < walletCount; i++) {
        out << "WALLET,Account," << wallets[i].ownerName << ","
            << wallets[i].privateKey << "," << wallets[i].publicKey << ","
            << wallets[i].address << "," << wallets[i].balance << ",,," << endl;
    }
    for (int i = 0; i < m.count; i++) {
        const Transaction& t = m.pendingTransactions[i];
        out << "TRANSACTION," << t.id << ",TX " << t.id << ","
            << t.senderAddress << "," << t.receiverAddress << ","
            << t.amount << "," << t.fee << "," << t.timestamp << ","
            << t.signature << "," << t.status << endl;
    }
    for (int i = 0; i < b.count; i++) {
        const EscrowOrder& e = b.orders[i];
        out << "ESCROW," << e.id << ",Order " << e.id << ","
            << e.studentAddress << "," << e.outletAddress << ","
            << e.deliveryAddress << "," << e.foodAmount << "," << e.deliveryFee << ","
            << e.timestamp << "," << e.state << endl;
    }

    out.close();
    return !out.fail();
}

bool loadData(const string& file, Wallet wallets[], int maxWallet, int& walletCount, Mempool& m, int& nextTransactionId, EscrowBook& b) {
    ifstream in(file.c_str());
    if (!in) return false;

    string line;
    if (!getline(in, line)) return false; // skip header row

    walletCount = 0;
    m.count = 0;
    b.count = 0;
    b.rejectedCount = 0;
    int maxTxId = 0;
    int maxEscrowId = 0;

    while (getline(in, line)) {
        if (line.empty()) continue;
        if (!line.empty() && line.back() == '\r') line.pop_back(); // handle Windows CRLF

        stringstream ss(line);
        string cols[10];
        for (int i = 0; i < 10; i++) {
            if (!getline(ss, cols[i], ',')) cols[i] = "";
        }

        if (cols[0] == "WALLET" && walletCount < maxWallet) {
            Wallet w;
            w.ownerName = cols[2];
            w.privateKey = stoull(cols[3]);
            w.publicKey = stoull(cols[4]);
            w.address = stoull(cols[5]);
            w.balance = stod(cols[6]);
            wallets[walletCount++] = w;
        }
        else if (cols[0] == "TRANSACTION" && m.count < m.maximumSize) {
            Transaction t;
            t.id = stoi(cols[1]);
            t.senderAddress = stoull(cols[3]);
            t.receiverAddress = stoull(cols[4]);
            t.amount = stod(cols[5]);
            t.fee = stod(cols[6]);
            t.timestamp = stoll(cols[7]);
            t.signature = stoull(cols[8]);
            t.status = stoi(cols[9]);
            m.pendingTransactions[m.count++] = t;
            if (t.id > maxTxId) maxTxId = t.id;
        }
        else if (cols[0] == "ESCROW" && b.count < b.maximumSize) {
            EscrowOrder e;
            e.id = stoi(cols[1]);
            e.studentAddress = stoull(cols[3]);
            e.outletAddress = stoull(cols[4]);
            e.deliveryAddress = stoull(cols[5]);
            e.foodAmount = stod(cols[6]);
            e.deliveryFee = stod(cols[7]);
            e.timestamp = stoll(cols[8]);
            e.state = stoi(cols[9]);
            b.orders[b.count++] = e;
            if (e.id > maxEscrowId) maxEscrowId = e.id;
        }
    }

    nextTransactionId = maxTxId + 1;
    b.nextId = maxEscrowId + 1;
    in.close();
    return true;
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


unsigned long long hashTransaction(const Transaction& t) {
    string ht = to_string(t.senderAddress) + "|" + to_string(t.receiverAddress) + "|" + to_string(t.timestamp) + "|" + to_string(t.fee) + "|" + to_string(t.amount);
    return hashString(ht);
}
unsigned long long computeMerkleRoot(const Transaction* txs, int count) {
    if (count == 0 || txs == nullptr) return hashString("");

    unsigned long long* level = new unsigned long long[count + 1];
    int n = count;
    for (int i = 0; i < n; i++) {
        level[i] = hashTransaction(txs[i]);
    }

    while (n > 1) {
        if (n % 2 == 1) {
            level[n] = level[n - 1];
            n++;
        }
        int m = 0;
        for (int i = 0; i < n; i += 2) {
            char pair[64];
            snprintf(pair, sizeof(pair), "%016llx%016llx", level[i], level[i + 1]);
            level[m++] = hashString(pair);
        }
        n = m;
    }

    unsigned long long root = level[0];
    delete[] level;
    return root;
}
unsigned long long computeBlockHash(const Block& b) {
    char buf[256];
    snprintf(buf, sizeof(buf), "%d|%lld|%016llx|%016llx|%d|%d",
        b.index, b.timestamp, b.previousHash, b.merkleRoot, b.nonce, b.difficulty);
    return hashString(buf);
}
bool meetsDifficulty(unsigned long long hash, int difficulty) {
    if (difficulty <= 0) return true;
    if (difficulty >= 16) return hash == 0ULL;
    return (hash >> (64 - difficulty * 4)) == 0ULL;
}
void mineBlock(Block* b, long& attempts, double& seconds) {
    b->merkleRoot = computeMerkleRoot(b->transactions, b->transactionCount);
    clock_t start = clock();
    b->nonce = 0;
    attempts = 0;
    while (true) {
        b->hash = computeBlockHash(*b);
        attempts++;
        if (meetsDifficulty(b->hash, b->difficulty)) break;
        b->nonce++;
    }
    seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
}
void initChain(Blockchain& c, int difficulty, double reward) {
    Block* g = new Block();
    g->index = 0;
    g->timestamp = time(0);
    g->previousHash = ZERO_HASH;
    g->difficulty = difficulty;
    g->transactions = nullptr;
    g->transactionCount = 0;
    g->next = nullptr;

    long a;
    double s;
    mineBlock(g, a, s);

    c.genesis = c.latestBlock = g;
    c.chainLength = 1;
    c.difficulty = difficulty;
    c.miningReward = reward;
}
Block* addBlock(Blockchain& c, const Transaction* txs, int n) {
    Block* b = new Block();
    b->index = c.chainLength;
    b->timestamp = time(0);
    b->previousHash = c.latestBlock->hash;
    b->difficulty = c.difficulty;
    b->transactionCount = n;
    b->next = nullptr;

    if (n > 0 && txs != nullptr) {
        b->transactions = new Transaction[n];
        for (int i = 0; i < n; i++) {
            b->transactions[i] = txs[i];
            b->transactions[i].status = CONFIRMED;
        }
    }
    else {
        b->transactions = nullptr;
    }

    long a;
    double s;
    mineBlock(b, a, s);
    printf("  mined block %d: nonce=%d attempts=%ld time=%.3fs hash=%016llx\n",
        b->index, b->nonce, a, s, b->hash);

    c.latestBlock->next = b;
    c.latestBlock = b;
    c.chainLength++;
    return b;
}
void freeChain(Blockchain& c) {
    Block* cur = c.genesis;
    while (cur) {
        Block* nx = cur->next;
        delete[] cur->transactions;
        delete cur;
        cur = nx;
    }
    c.genesis = c.latestBlock = nullptr;
    c.chainLength = 0;
}
bool verifyChain(const Blockchain& c) {
    const Block* cur = c.genesis;
    const Block* prev = nullptr;
    int expectedIndex = 0;

    while (cur) {
        if (cur->index != expectedIndex) {
            printf("FAIL at block %d: index out of sequence\n", expectedIndex);
            return false;
        }

        unsigned long long h = computeBlockHash(*cur);
        if (h != cur->hash) {
            printf("FAIL at block %d: stored hash does not match recomputed hash\n", cur->index);
            return false;
        }

        unsigned long long expectPrev = prev ? prev->hash : ZERO_HASH;
        if (cur->previousHash != expectPrev) {
            printf("FAIL at block %d: previous-hash link broken\n", cur->index);
            return false;
        }

        if (cur->difficulty < c.difficulty || !meetsDifficulty(cur->hash, cur->difficulty)) {
            printf("FAIL at block %d: proof-of-work condition not met\n", cur->index);
            return false;
        }

        unsigned long long m = computeMerkleRoot(cur->transactions, cur->transactionCount);
        if (m != cur->merkleRoot) {
            printf("FAIL at block %d: Merkle root does not match the transactions\n", cur->index);
            return false;
        }

        prev = cur;
        cur = cur->next;
        expectedIndex++;
    }
    printf("OK: chain valid (%d blocks)\n", c.chainLength);
    return true;
}
void handleMineBlock(Blockchain& c, Mempool& m, Wallet wallets[], int walletCount) {
    if (walletCount <= 0) {
        cout << "Create at least one wallet first to receive the mining reward." << endl;
        return;
    }
    if (m.count == 0) {
        cout << "Mempool is empty. No transactions to mine." << endl;
        return;
    }
    unsigned long long minerAddr;
    cout << "Enter Miner's wallet address: ";
    if (!readULL(minerAddr)) {
        cout << "Invalid address." << endl;
        return;
    }
    int minerIdx = findWalletByAddress(wallets, walletCount, minerAddr);
    if (minerIdx == -1) {
        cout << "Miner wallet not found." << endl;
        return;
    }
    Transaction* validTxs = new Transaction[m.count];
    int validCount = 0;
    double totalFees = 0.0;
    for (int i = 0; i < m.count; i++) {
        string reason;
        if (validateTransaction(wallets, m.pendingTransactions[i], walletCount, reason)) {
            int s = findWalletByAddress(wallets, walletCount, m.pendingTransactions[i].senderAddress);
            int r = findWalletByAddress(wallets, walletCount, m.pendingTransactions[i].receiverAddress);
            wallets[s].balance -= (m.pendingTransactions[i].amount + m.pendingTransactions[i].fee);
            wallets[r].balance += m.pendingTransactions[i].amount;
            totalFees += m.pendingTransactions[i].fee;
            validTxs[validCount++] = m.pendingTransactions[i];
        }
        else {
            cout << "Skipping invalid transaction ID " << m.pendingTransactions[i].id << ": " << reason << endl;
        }
    }
    if (validCount == 0) {
        cout << "No valid transactions left to mine." << endl;
        delete[] validTxs;
        m.count = 0;
        return;
    }
    addBlock(c, validTxs, validCount);
    wallets[minerIdx].balance += (c.miningReward + totalFees);
    cout << "Miner (" << wallets[minerIdx].ownerName << ") rewarded " << (c.miningReward + totalFees) << endl;
    delete[] validTxs;
    m.count = 0; // clear mempool
}
void showBlockchain(const Blockchain& c) {
    const Block* cur = c.genesis;
    cout << "\n=== BLOCKCHAIN (Length: " << c.chainLength << ", Difficulty: " << c.difficulty << ") ===" << endl;
    while (cur) {
        printf("Block #%d | Nonce: %d | PrevHash: %016llx | MerkleRoot: %016llx | Hash: %016llx | Txs: %d\n",
            cur->index, cur->nonce, cur->previousHash, cur->merkleRoot, cur->hash, cur->transactionCount);
        for (int i = 0; i < cur->transactionCount; i++) {
            const Transaction& t = cur->transactions[i];
            cout << "   -> Tx #" << t.id << ": " << t.senderAddress << " -> " << t.receiverAddress
                << " | Amount: " << t.amount << " | Fee: " << t.fee << " | Status: " << statusToText(t.status) << endl;
        }
        cur = cur->next;
    }
}
unsigned long long signTransaction(const Transaction& t, unsigned long long privateKey) {
    return hashString((to_string(hashTransaction(t))) + "|" + to_string(privateKey));
}
bool verifySignature(const Transaction& t, unsigned long long publicKey) {
    if (publicKey % 3 != 0) {
        return false;
    }
    unsigned long long privateKey = publicKey / 3;
    return t.signature == signTransaction(t, privateKey);
}
