#include <iostream>
#include<string>
#include <cctype>
#include <ctime>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <cstdio>

using namespace std;

// ===== DATA STRUCTURES =====
// --- Wallets ---
struct Wallet {
    string ownerName;
    unsigned long long publicKey;
    unsigned long long privateKey;
    unsigned long long address;
    double balance;
    bool blacklisted;
};
// --- Transactions ---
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
// --- Blockchain ---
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
    string data;
};
struct Blockchain {
    Block* genesis;
    Block* latestBlock;
    int chainLength;
    int difficulty;
    double miningReward;
};
// --- Mempool ---
struct Mempool {
    Transaction* pendingTransactions;
    int count;
    int maximumSize;
};
// --- Escrow ---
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

// ===== CONSTANTS AND GLOBALS =====
// --- Hash seeds (from team roll numbers) ---
static const long long ID1 = 588839;
static const long long ID2 = 594915;
static const long long ID3 = 597972;
static const unsigned long long SEED1 = (ID1 * ID2) ^ (ID3 * 1000003ULL);
static const unsigned long long SEED2 = (ID1 + ID2 + ID3) * 0x9E3779B97F4A7C15ULL;
// --- Blockchain constants ---
const unsigned long long ZERO_HASH = 0ULL;
const string GENESIS_DATA = "Team: Foodies | Members: Mustafa Asim; Uzair Hassan Farooq; Muhammad Daud | Message: Good food. Fair delivery. Trusted transactions.";
const unsigned long long COINBASE_ADDRESS = 0ULL;   // "sender" of reward transactions
// --- Session statistics counters ---
int blocksMined = 0;
long totalAttempts = 0;
double totalMiningTime = 0;
double totalFeesCollected = 0;
int transactionsEntered = 0;
int transactionsMined = 0;
int rejectedTotal = 0;
string rejectedReasons[100];
// --- Admin ---
const string ADMIN_PASSWORD = "foodies123";
// --- Escrow address ---
const unsigned long long ESCROW_ADDRESS = 1ULL;   // fake address that means "the escrow"
// --- Transaction status ---
const int PENDING = 0;
const int CONFIRMED = 1;
const int REJECTED = 2;

// ===== FUNCTION PROTOTYPES =====
// --- Hashing ---
static unsigned long long rotateLeft(unsigned long long, int);
unsigned long long hashString(const string& input);
unsigned long long hashString(const string&);
// --- Menu And Input ---
void showMenu();
bool readInt(int&);
bool readULL(unsigned long long&);
bool readDouble(double& value);
// --- Wallets ---
bool createWallet(Wallet wallets[], int&, int, string&, int);
int findWalletByName(Wallet wallets[], int&, string);
int findWalletByAddress(Wallet wallets[], int&, unsigned long long);
void showWallet(Wallet wallets[], int&);
// --- Transactions And Signatures ---
bool validateTransaction(Wallet wallets[], const Transaction& t, int, string&);
void handleCreateTransaction(Wallet wallets[], int, int&, Mempool&);
string statusToText(int status);
unsigned long long hashTransaction(const Transaction& t);
unsigned long long signTransaction(const Transaction& t, unsigned long long privateKey);
bool verifySignature(const Transaction& t, unsigned long long publicKey);
// --- Mempool ---
void initMempool(Mempool& m, int);
bool addToMempool(Mempool& m, const Transaction& t);
void showMempool(const Mempool& m);
void freeMempool(Mempool& m);
void sortMempoolByFee(Mempool& m);
// --- Blockchain And Mining ---
unsigned long long computeMerkleRoot(const Transaction* txs, int);
unsigned long long computeBlockHash(const Block& b);
bool meetsDifficulty(unsigned long long, int);
void mineBlock(Block* b, long&, double&);
void initChain(Blockchain& c, int, double = 10.0);
Block* addBlock(Blockchain& c, const Transaction* txs, int);
void freeChain(Blockchain& c);
void handleMineBlock(Blockchain& c, Mempool& m, Wallet wallets[], int);
void showBlockchain(const Blockchain& c);
// --- Verification And Tamper Demo ---
bool verifyChain(const Blockchain& c, Wallet wallets[], int walletCount);
int countTransactionId(const Blockchain& c, int id);
void handleTamper(Blockchain& c, Wallet wallets[], int walletCount);
// --- Escrow ---
void initEscrowBook(EscrowBook& b, int maxSize);
void freeEscrowBook(EscrowBook& b);
string escrowStateToText(int state);
int findEscrowById(const EscrowBook& b, int id);
Transaction makeEscrowRecord(int id, unsigned long long from, unsigned long long to, double amount);
void handleCreateEscrow(Wallet wallets[], int walletCount, EscrowBook& book, int& nextTxId, Mempool& mempool);
void handleConfirmDelivery(Wallet wallets[], int walletCount, EscrowBook& book, int& nextTxId, Mempool& mempool);
void handleRefundEscrow(Wallet wallets[], int walletCount, EscrowBook& book, int& nextTxId, Mempool& mempool);
void showEscrowOrders(const EscrowBook& b);
// --- Admin (Blacklist) ---
void handleAdmin(Wallet wallets[], int walletCount);
// --- Explorer And Statistics ---
void showExplorer(Wallet wallets[], int walletCount, const Mempool& m, const EscrowBook& b, const Blockchain& c);
void showStatistics(Wallet wallets[], int walletCount, const Mempool& m, const EscrowBook& b);
void logRejection(string);
void showSessionReport(Wallet wallets[], int walletCount, const Mempool& m, const EscrowBook& b);
// --- File Handling ---
bool saveData(const string& file, Wallet wallets[], int walletCount, const Mempool& m, int nextTransactionId, const EscrowBook& b, const Blockchain& c);
bool loadData(const string& file, Wallet wallets[], int maxWallet, int& walletCount, Mempool& m, int& nextTransactionId, EscrowBook& b, Blockchain& c);
bool readWalletsFromFile(ifstream& in, Wallet tmpW[], int maxWallet, int& wc);
bool readMempoolFromFile(ifstream& in, Transaction tmpT[], int maxSize, int& tc);
bool readEscrowFromFile(ifstream& in, EscrowOrder tmpE[], int maxSize, int& ec, int& nextEsc, int& rejected);
bool readChainFromFile(ifstream& in, Blockchain& temp);
bool checksumMatches(const string& file);
// --- Demos And Sample Data ---
void showAvalancheDemo();
void addSampleData(Wallet wallets[], int& walletCount, int maxWallet);

// ===== MAIN =====
// Sets up the data, runs the menu loop and frees all memory.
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

    
    EscrowBook escrowBook;
    const int maxEscrow = 100;
    initEscrowBook(escrowBook, maxEscrow);
    const string dataFile = "campusbite_data.txt";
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
        case 7:
            handleMineBlock(chain, mempool, wallets, walletCount);
            break;
        case 8:
            showBlockchain(chain);
            break;
        case 9:
            verifyChain(chain, wallets, walletCount);
            break;
        case 10:
            handleCreateEscrow(wallets, walletCount, escrowBook, nextTransactionId, mempool);
            break;
        case 11:
            handleConfirmDelivery(wallets, walletCount, escrowBook, nextTransactionId, mempool);
            break;
        case 12:
            handleRefundEscrow(wallets, walletCount, escrowBook, nextTransactionId, mempool);
            break;
        case 13:
            showEscrowOrders(escrowBook);
            break;
        case 14:
            showExplorer(wallets, walletCount, mempool, escrowBook, chain);
            break;
        case 15:
            showSessionReport(wallets, walletCount, mempool, escrowBook);
            break;
        case 16:
                        if (saveData(dataFile, wallets, walletCount, mempool, nextTransactionId, escrowBook, chain))
                cout << "Data saved to " << dataFile << endl;
            else
                cout << "Could not save data." << endl;
            break;
        case 17:
                        if (loadData(dataFile, wallets, maxWallet, walletCount, mempool, nextTransactionId, escrowBook, chain))
                cout << "Data loaded from " << dataFile << endl;
            else
                cout << "Could not load data (file missing or invalid). Current data unchanged." << endl;
            break;

        case 18:
            handleTamper(chain, wallets, walletCount);
            break;
        case 19:
            handleAdmin(wallets, walletCount);
            break;  
        case 20:
            showAvalancheDemo();
            break;
        case 21:
            addSampleData(wallets, walletCount, maxWallet);
            break;          
        case 0:
            cout << "Exiting Program.." << endl;
            showSessionReport(wallets, walletCount, mempool, escrowBook);
            break;
        default:
            cout << "Invalid Input!" << endl;
            break;
        }

    } while (choice != 0);

    freeChain(chain);
    freeMempool(mempool);
    freeEscrowBook(escrowBook);
    return 0;
}

// ===== HASHING =====
// Rotates the bits of x left by r places.
static unsigned long long rotateLeft(unsigned long long x, int r) {
    return (x << r) | (x >> (64 - r));
}

// Custom 64-bit hash, seeded from the team's roll numbers.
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

// ===== MENU AND INPUT =====
// Prints the main menu.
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
    cout << "18. Tamper Demo" << endl;  
    cout << "19. Admin (Blacklist)" << endl; 
    cout << "20. Avalanche Demo" << endl;
    cout << "21. Load Sample Data" << endl;                    
    cout << "0. Exit" << endl;
    cout << "Enter your choice: ";


}

// Reads a non-negative whole number; returns false on bad input.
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

// Reads a large whole number (used for addresses).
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

// Reads a non-negative decimal number.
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

// ===== WALLETS =====
// Creates a wallet with a new key pair and address.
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
    w.blacklisted = false;
    wallets[walletCount++] = w;
    cout << "Wallet Created Successfully." << endl;
    return true;
}

// Returns the wallet's position by name, or -1.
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

// Returns the wallet's position by address, or -1.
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

// Lists all wallets and their balances.
void showWallet(Wallet wallets[], int& count) {
    if (count <= 0) {
        cout << "No wallets found!" << endl;
    }
    if (count > 0) {
        cout << count << " Wallets found" << endl;
        for (int i = 0; i < count; i++) {
                        cout << "Wallet " << i + 1 << " | Name: " << wallets[i].ownerName << " | Address: " << wallets[i].address << " | Balance: " << wallets[i].balance;
            if (wallets[i].blacklisted) cout << " | BLACKLISTED";
            cout << endl;
            }

    }
}

// ===== TRANSACTIONS AND SIGNATURES =====
// Checks a transfer against all rules; 'out' receives the reason if it fails.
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
    else if (wallets[s].blacklisted) {
        out = "Sender wallet is blacklisted!";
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

// Reads, validates, signs and queues a transfer.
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
    transactionsEntered++;

    t.senderAddress = senderAddress;
    t.receiverAddress = receiverAddress;
    t.amount = amount;
    t.fee = fee;
    t.timestamp = time(0);
    t.signature = 0;
    t.status = PENDING;

    if (!(validateTransaction(wallets, t, walletCount, out))) {
        t.status = REJECTED;
        cout << "Transaction rejected: " << out << endl;
        logRejection("Transaction #" + to_string(t.id) + ": " + out);
        return;
    }
    int s = findWalletByAddress(wallets, walletCount, t.senderAddress);
    t.signature = signTransaction(t, wallets[s].privateKey);
    if (!verifySignature(t, wallets[s].publicKey)) {
        t.status = REJECTED;
        cout << "Transaction rejected: Invalid signature." << endl;
        logRejection("Transaction #" + to_string(t.id) + ": Invalid signature");
        return;
    }

    if (!addToMempool(mempool, t)) {
        t.status = REJECTED;
        cout << "Mempool is full. Transaction rejected." << endl;
        logRejection("Transaction #" + to_string(t.id) + ": Mempool is full");
        return;
    }
    cout << "Transaction queued." << endl;
}

// Converts a status number to words.
string statusToText(int status) {
    if (status == PENDING)   return "Pending";
    if (status == CONFIRMED) return "Confirmed";
    if (status == REJECTED)  return "Rejected";
    return "Unknown";
}

// Hashes the contents of a transaction.
unsigned long long hashTransaction(const Transaction& t){
    string ht = to_string(t.id) + "|" + to_string(t.senderAddress) + "|" + to_string(t.receiverAddress) + "|" + to_string(t.timestamp) + "|" + to_string(t.fee) + "|" + to_string(t.amount);
    return hashString(ht);
}

// Toy signature: hash of the transaction hash and private key.
unsigned long long signTransaction(const Transaction& t, unsigned long long privateKey){
    return hashString((to_string(hashTransaction(t))) + "|" + to_string(privateKey));
}

// Rebuilds the signature from the public key and compares.
bool verifySignature(const Transaction& t, unsigned long long publicKey){
    if(publicKey % 3 != 0){
        return false;
    }
    unsigned long long privateKey = publicKey / 3;
    return t.signature == signTransaction(t,privateKey);
}

// ===== MEMPOOL =====
// Allocates the mempool array.
void initMempool(Mempool& m, int maxSize) {
    m.count = 0;
    m.pendingTransactions = new Transaction[maxSize];
    m.maximumSize = maxSize;
}

// Adds a transaction; returns false if the mempool is full.
bool addToMempool(Mempool& m, const Transaction& t) {
    if (m.count >= m.maximumSize) {
        return false;
    }
    m.pendingTransactions[m.count] = t;
    m.count++;
    return true;

}

// Prints all pending transactions.
void showMempool(const Mempool& m) {
    if (m.count == 0) {
        cout << "Mempool is empty" << endl;
    }
    else {
        cout << "Mempool contains " << m.count << " Transactions." << endl;
        for (int i = 0; i < m.count; i++) {
            cout << "ID: " << m.pendingTransactions[i].id << " | Sender Address: " << m.pendingTransactions[i].senderAddress << " | Receivers Address: " << m.pendingTransactions[i].receiverAddress;
            cout << " | Amount : " << m.pendingTransactions[i].amount << " | Fee: "<< m.pendingTransactions[i].fee << " | Status: " << statusToText(m.pendingTransactions[i].status);
            cout << " | Signature: " << m.pendingTransactions[i].signature;
            cout <<endl;
        }

    }
}

// Frees the mempool array.
void freeMempool(Mempool& m) {
    delete[] m.pendingTransactions;
    m.pendingTransactions = nullptr;
    m.count = 0;

}

// Orders the mempool so the highest fee comes first (bubble sort).
void sortMempoolByFee(Mempool& m) {
    for (int i = 0; i < m.count - 1; i++) {
        for (int j = 0; j < m.count - 1 - i; j++) {
            if (m.pendingTransactions[j].fee < m.pendingTransactions[j + 1].fee) {
                Transaction temp = m.pendingTransactions[j];
                m.pendingTransactions[j] = m.pendingTransactions[j + 1];
                m.pendingTransactions[j + 1] = temp;
            }
        }
    }
}

// ===== BLOCKCHAIN AND MINING =====
// Pairs hashes until one remains; an odd last hash is duplicated.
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
            string pair = to_string(level[i]) + "|" + to_string(level[i + 1]);
            level[m++] = hashString(pair);
        }
        n = m;
    }

    unsigned long long root = level[0];
    delete[] level;
    return root;
}

// Hashes the block header and data.
unsigned long long computeBlockHash(const Block& b) {
    string s = to_string(b.index) + "|" + to_string(b.timestamp) + "|" +
               to_string(b.previousHash) + "|" + to_string(b.merkleRoot) + "|" +
               to_string(b.nonce) + "|" + to_string(b.difficulty) + "|" + b.data;
    return hashString(s);
}

// True if the hash is below the difficulty limit.
bool meetsDifficulty(unsigned long long hash, int difficulty) {
    if (difficulty <= 0) return true;
    if (difficulty >= 16) return hash == 0ULL;
    // the hash must be smaller than a limit; a higher difficulty means a smaller limit
    unsigned long long limit = 1;
    for (int i = 0; i < 16 - difficulty; i++) {
        limit = limit * 16;
    }
    return hash < limit;
}

// Proof-of-work: increases the nonce until the hash qualifies.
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

// Creates and mines the genesis block.
void initChain(Blockchain& c, int difficulty, double reward) {
    Block* g = new Block();
    g->index = 0;
    g->timestamp = 1767225600;
    g->previousHash = ZERO_HASH;
    g->difficulty = difficulty;
    g->data = GENESIS_DATA; 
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

// Builds, mines and links a new block.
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
    blocksMined++;                    
    totalAttempts += a;               
    totalMiningTime += s; 
    printf("  mined block %d: nonce=%d attempts=%ld time=%.3fs hash=%016llx\n",
        b->index, b->nonce, a, s, b->hash);

    c.latestBlock->next = b;
    c.latestBlock = b;
    c.chainLength++;
    return b;
}

// Frees every block and its transactions.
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

// Mines the mempool, highest fee first, and pays the miner.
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

    sortMempoolByFee(m);                          // highest fee first

    // step 1: collect the valid transactions
    Transaction* validTxs = new Transaction[m.count];
    int count = 0;
    double totalFees = 0.0;
    for (int i = 0; i < m.count; i++) {
        string reason;
        if (m.pendingTransactions[i].senderAddress == ESCROW_ADDRESS || m.pendingTransactions[i].receiverAddress == ESCROW_ADDRESS) {
            validTxs[count++] = m.pendingTransactions[i];     // balances were already moved by the escrow action
        }
        else if (validateTransaction(wallets, m.pendingTransactions[i], walletCount, reason)) {
            int s = findWalletByAddress(wallets, walletCount, m.pendingTransactions[i].senderAddress);
            int r = findWalletByAddress(wallets, walletCount, m.pendingTransactions[i].receiverAddress);
            wallets[s].balance -= (m.pendingTransactions[i].amount + m.pendingTransactions[i].fee);
            wallets[r].balance += m.pendingTransactions[i].amount;
            totalFees += m.pendingTransactions[i].fee;
            validTxs[count++] = m.pendingTransactions[i];
        }
        else {
            cout << "Skipping invalid transaction ID " << m.pendingTransactions[i].id << ": " << reason << endl;
            logRejection("Transaction #" + to_string(m.pendingTransactions[i].id) + " (at mining): " + reason);
        }
    }
    if (count == 0) {
        cout << "No valid transactions left to mine." << endl;
        delete[] validTxs;
        m.count = 0;
        return;
    }

    // step 2: build the reward (reward + collected fees, created from nothing, paid to the miner)
    Transaction cb;
    cb.id = 0;
    cb.senderAddress = COINBASE_ADDRESS;
    cb.receiverAddress = minerAddr;
    cb.amount = c.miningReward + totalFees;
    cb.fee = 0.0;
    cb.timestamp = time(0);
    cb.signature = 0;
    cb.status = CONFIRMED;

    // step 3: put the reward first, then the other transactions
    Transaction* blockTxs = new Transaction[count + 1];
    blockTxs[0] = cb;
    for (int i = 0; i < count; i++) {
        blockTxs[i + 1] = validTxs[i];
    }

    addBlock(c, blockTxs, count + 1);
    totalFeesCollected += totalFees;
    transactionsMined += count;
    wallets[minerIdx].balance += cb.amount;
    cout << "Miner (" << wallets[minerIdx].ownerName << ") rewarded " << cb.amount
         << " (reward " << c.miningReward << " + fees " << totalFees << ")" << endl;
    delete[] validTxs;
    delete[] blockTxs;
    m.count = 0;                                  // clear mempool
}

// Prints every block and transaction.
void showBlockchain(const Blockchain& c) {
    const Block* cur = c.genesis;
    cout << "\n=== BLOCKCHAIN (Length: " << c.chainLength << ", Difficulty: " << c.difficulty << ") ===" << endl;
    while (cur) {
        printf("Block #%d | Nonce: %d | PrevHash: %016llx | MerkleRoot: %016llx | Hash: %016llx | Txs: %d\n",
            cur->index, cur->nonce, cur->previousHash, cur->merkleRoot, cur->hash, cur->transactionCount);
        if (!cur->data.empty()) {
            cout << "   Genesis data: " << cur->data << endl;
        }
        for (int i = 0; i < cur->transactionCount; i++) {
            const Transaction& t = cur->transactions[i];
            if (t.senderAddress == COINBASE_ADDRESS)
                cout << "   -> COINBASE reward -> " << t.receiverAddress << " | Amount: " << t.amount << endl;
            else
                cout << "   -> Tx #" << t.id << ": " << t.senderAddress << " -> " << t.receiverAddress
                    << " | Amount: " << t.amount << " | Fee: " << t.fee << " | Status: " << statusToText(t.status) << endl;
        }
        cur = cur->next;
    }
}

// ===== VERIFICATION AND TAMPER DEMO =====
// Walks the chain and reports the first failure.
bool verifyChain(const Blockchain& c, Wallet wallets[], int walletCount) {
    const Block* cur = c.genesis;
    const Block* prev = nullptr;
    int expectedIndex = 0;

    while (cur) {
        if (cur->index != expectedIndex) {
            printf("FAIL at block %d: index out of sequence\n", expectedIndex);
            return false;
        }
        if (cur->index == 0 && cur->data != GENESIS_DATA) {
            printf("FAIL at block 0: genesis data was altered\n");
            return false;
        }

        unsigned long long h = computeBlockHash(*cur);
        if (h != cur->hash) {
            printf("FAIL at block %d: stored hash does not match recomputed hash\n", cur->index);
            return false;
        }

        unsigned long long expectPrev;
        if (prev != nullptr) {
            expectPrev = prev->hash;
        }
        else {
            expectPrev = ZERO_HASH;
        }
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

        // check every transaction in this block
        for (int i = 0; i < cur->transactionCount; i++) {
            const Transaction& t = cur->transactions[i];
            if (t.status != CONFIRMED) {
                printf("FAIL at block %d: Tx #%d status was altered\n", cur->index, t.id);
                return false;
            }
            if ((t.senderAddress == COINBASE_ADDRESS || t.senderAddress == ESCROW_ADDRESS) && t.signature != 0) {
                printf("FAIL at block %d: unsigned record has a signature\n", cur->index);
                return false;
            }
            if (t.senderAddress == COINBASE_ADDRESS) continue;

            // (f) double spend: the same transaction ID must not appear twice in the chain
            int copies = countTransactionId(c, t.id);
            if (copies > 1) {
                printf("FAIL at block %d: Tx #%d appears more than once (double-spend)\n", cur->index, t.id);
                return false;
            }

            if (t.senderAddress == ESCROW_ADDRESS) continue;

            // (e) signature must match the sender's key
            int s = findWalletByAddress(wallets, walletCount, t.senderAddress);
            if (s == -1 || !verifySignature(t, wallets[s].publicKey)) {
                printf("FAIL at block %d: Tx #%d has an invalid signature\n", cur->index, t.id);
                return false;
            }

        }

        prev = cur;
        cur = cur->next;
        expectedIndex++;
    }

    // (f) no wallet may have a negative balance
    for (int i = 0; i < walletCount; i++) {
        if (wallets[i].balance < 0) {
            printf("FAIL: wallet %s has a negative balance\n", wallets[i].ownerName.c_str());
            return false;
        }
    }

    printf("OK: chain valid (%d blocks)\n", c.chainLength);
    return true;
}

// Counts how many times a transaction ID appears in the whole chain (rewards are not counted).
int countTransactionId(const Blockchain& c, int id) {
    int copies = 0;
    const Block* b = c.genesis;
    while (b) {
        for (int j = 0; j < b->transactionCount; j++) {
            if (b->transactions[j].senderAddress != COINBASE_ADDRESS && b->transactions[j].id == id) {
                copies++;
            }
        }
        b = b->next;
    }
    return copies;
}

// Changes a value, shows the verifier catching it, then restores it.
void handleTamper(Blockchain& c, Wallet wallets[], int walletCount) {
    if (c.chainLength < 2) {
        cout << "Mine at least one block first." << endl;
        return;
    }
    cout << "\n--- TAMPER DEMO ---" << endl;
    cout << "1. Change a transaction amount" << endl;
    cout << "2. Change a block's previous hash" << endl;
    cout << "3. Forge a transaction signature" << endl;
    cout << "4. Change the genesis message" << endl;
    cout << "5. Make a wallet balance negative" << endl;
    cout << "0. Back" << endl;
    cout << "Enter your choice: ";
    int choice;
    if (!readInt(choice)) {
        cout << "Please enter a number." << endl;
        return;
    }

    if (choice == 1 || choice == 2 || choice == 3) {
        int blockNumber;
        cout << "Enter block number (1 to " << c.chainLength - 1 << "): ";
        if (!readInt(blockNumber) || blockNumber < 1 || blockNumber >= c.chainLength) {
            cout << "Invalid block number." << endl;
            return;
        }
        // walk along the chain until we reach that block
        Block* b = c.genesis;
        while (b->index != blockNumber) {
            b = b->next;
        }

        if (choice == 2) {
            unsigned long long old = b->previousHash;
            b->previousHash = old + 1;
            cout << "\nTampered: previous hash changed. Verifying..." << endl;
            verifyChain(c, wallets, walletCount);
            b->previousHash = old;
        }
        else {
            // choices 1 and 3 need a transaction. Position 0 is the reward, so start from 1.
            int pos;
            cout << "Enter transaction number (1 to " << b->transactionCount - 1 << "): ";
            if (!readInt(pos) || pos < 1 || pos >= b->transactionCount) {
                cout << "Invalid transaction number." << endl;
                return;
            }
            if (choice == 1) {
                double old = b->transactions[pos].amount;
                b->transactions[pos].amount = old + 1000;
                cout << "\nTampered: amount changed. Verifying..." << endl;
                verifyChain(c, wallets, walletCount);
                b->transactions[pos].amount = old;
            }
            else {
                unsigned long long old = b->transactions[pos].signature;
                b->transactions[pos].signature = old + 1;
                cout << "\nTampered: signature forged. Verifying..." << endl;
                verifyChain(c, wallets, walletCount);
                b->transactions[pos].signature = old;
            }
        }
    }
    else if (choice == 4) {
        string old = c.genesis->data;
        c.genesis->data = "Hacked message";
        cout << "\nTampered: genesis message changed. Verifying..." << endl;
        verifyChain(c, wallets, walletCount);
        c.genesis->data = old;
    }
    else if (choice == 5) {
        unsigned long long addr;
        cout << "Enter wallet address: ";
        if (!readULL(addr)) {
            cout << "Invalid address." << endl;
            return;
        }
        int w = findWalletByAddress(wallets, walletCount, addr);
        if (w == -1) {
            cout << "Wallet not found." << endl;
            return;
        }
        double old = wallets[w].balance;
        wallets[w].balance = -50;
        cout << "\nTampered: balance set to -50. Verifying..." << endl;
        verifyChain(c, wallets, walletCount);
        wallets[w].balance = old;
    }
    else if (choice != 0) {
        cout << "Invalid Input!" << endl;
        return;
    }

    if (choice >= 1 && choice <= 5) {
        cout << "\nOriginal value put back. Verifying again:" << endl;
        verifyChain(c, wallets, walletCount);
    }
}

// ===== ESCROW =====
// Allocates the escrow order array.
void initEscrowBook(EscrowBook& b, int maxSize) {
    b.orders = new EscrowOrder[maxSize];
    b.count = 0;
    b.maximumSize = maxSize;
    b.nextId = 1;
    b.rejectedCount = 0;
}

// Frees the escrow order array.
void freeEscrowBook(EscrowBook& b) {
    delete[] b.orders;
    b.orders = nullptr;
    b.count = 0;
}

// Converts an escrow state to words.
string escrowStateToText(int state) {
    if (state == ESCROW_HELD)     return "Held in Escrow";
    if (state == ESCROW_RELEASED) return "Released";
    if (state == ESCROW_REFUNDED) return "Refunded";
    return "Unknown";
}

// Returns the order's position, or -1.
int findEscrowById(const EscrowBook& b, int id) {
    for (int i = 0; i < b.count; i++) {
        if (b.orders[i].id == id) return i;
    }
    return -1;
}

// Builds a zero-fee record for an escrow movement.
Transaction makeEscrowRecord(int id, unsigned long long from, unsigned long long to, double amount) {
    Transaction t;
    t.id = id;
    t.senderAddress = from;
    t.receiverAddress = to;
    t.amount = amount;
    t.fee = 0.0;
    t.timestamp = time(0);
    t.signature = 0;
    t.status = PENDING;
    return t;
}

// Reserves the student's money and queues the lock record.
void handleCreateEscrow(Wallet wallets[], int walletCount, EscrowBook& book, int& nextTxId, Mempool& mempool) {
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
    else if (wallets[s].blacklisted)          reason = "Student wallet is blacklisted!";
    else if (wallets[s].balance < food + deliveryFee) reason = "Insufficient Balance!";
    else if (book.count >= book.maximumSize)  reason = "Escrow book is full!";
    else if (mempool.count >= mempool.maximumSize) reason = "Mempool is full!";

    if (reason != "") {
        book.rejectedCount++;
        logRejection("Escrow order: " + reason);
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

    // record on the chain: Student -> Escrow, signed by the student
    Transaction rec = makeEscrowRecord(nextTxId++, studentAddr, ESCROW_ADDRESS, food + deliveryFee);
    rec.signature = signTransaction(rec, wallets[s].privateKey);
    addToMempool(mempool, rec);

    cout << "Escrow order #" << e.id << " created. " << (food + deliveryFee)
        << " reserved from " << wallets[s].ownerName << "'s balance and held until delivery is confirmed." << endl;
    cout << "Escrow record queued for mining." << endl;
}

// Releases held money to the outlet and delivery partner.
void handleConfirmDelivery(Wallet wallets[], int walletCount, EscrowBook& book, int& nextTxId, Mempool& mempool) {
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
    if (mempool.count + 2 > mempool.maximumSize) {
        cout << "Mempool is full. Mine a block first." << endl;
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

    // record on the chain: Escrow -> Outlet and Escrow -> Delivery partner
    addToMempool(mempool, makeEscrowRecord(nextTxId++, ESCROW_ADDRESS, e.outletAddress, e.foodAmount));
    addToMempool(mempool, makeEscrowRecord(nextTxId++, ESCROW_ADDRESS, e.deliveryAddress, e.deliveryFee));

    cout << "Delivery confirmed. " << e.foodAmount << " released to " << wallets[o].ownerName
        << " (Food Outlet) and " << e.deliveryFee << " released to " << wallets[d].ownerName
        << " (Delivery Partner)." << endl;
    cout << "Release records queued for mining." << endl;
}

// Returns held money to the student.
void handleRefundEscrow(Wallet wallets[], int walletCount, EscrowBook& book, int& nextTxId, Mempool& mempool) {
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
    if (mempool.count >= mempool.maximumSize) {
        cout << "Mempool is full. Mine a block first." << endl;
        return;
    }

    wallets[s].balance += (e.foodAmount + e.deliveryFee);
    e.state = ESCROW_REFUNDED;

    // record on the chain: Escrow -> Student
    addToMempool(mempool, makeEscrowRecord(nextTxId++, ESCROW_ADDRESS, e.studentAddress, e.foodAmount + e.deliveryFee));

    cout << "Order #" << e.id << " cancelled. " << (e.foodAmount + e.deliveryFee)
        << " refunded to " << wallets[s].ownerName << "." << endl;
    cout << "Refund record queued for mining." << endl;
}

// Lists all escrow orders.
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

// ===== ADMIN (BLACKLIST) =====
// Password-protected blacklist menu.
void handleAdmin(Wallet wallets[], int walletCount) {
    string password;
    cout << "Enter admin password: ";
    getline(cin, password);
    if (password != ADMIN_PASSWORD) {
        cout << "Wrong password. Access denied." << endl;
        return;
    }

    cout << "\n--- ADMIN ---" << endl;
    cout << "1. Blacklist a wallet" << endl;
    cout << "2. Remove a wallet from the blacklist" << endl;
    cout << "3. Show blacklisted wallets" << endl;
    cout << "0. Back" << endl;
    cout << "Enter your choice: ";
    int choice;
    if (!readInt(choice)) {
        cout << "Please enter a number." << endl;
        return;
    }

    if (choice == 1 || choice == 2) {
        unsigned long long addr;
        cout << "Enter wallet address: ";
        if (!readULL(addr)) {
            cout << "Invalid address." << endl;
            return;
        }
        int w = findWalletByAddress(wallets, walletCount, addr);
        if (w == -1) {
            cout << "Wallet not found." << endl;
            return;
        }
        if (choice == 1) {
            wallets[w].blacklisted = true;
            cout << wallets[w].ownerName << " is now blacklisted." << endl;
        }
        else {
            wallets[w].blacklisted = false;
            cout << wallets[w].ownerName << " is removed from the blacklist." << endl;
        }
    }
    else if (choice == 3) {
        int shown = 0;
        for (int i = 0; i < walletCount; i++) {
            if (wallets[i].blacklisted) {
                cout << wallets[i].ownerName << " | Address: " << wallets[i].address << endl;
                shown++;
            }
        }
        if (shown == 0) cout << "No wallets are blacklisted." << endl;
    }
    else if (choice != 0) {
        cout << "Invalid Input!" << endl;
    }
}

// ===== EXPLORER AND STATISTICS =====
// Sub-menu for browsing wallets, orders and blocks.
void showExplorer(Wallet wallets[], int walletCount, const Mempool& m, const EscrowBook& b, const Blockchain& c) {
    int choice = -1;
    do {
        cout << endl << "--- Explorer ---" << endl;
        cout << "1. Wallet Balances" << endl;
        cout << "2. Pending Transactions (Mempool)" << endl;
        cout << "3. Escrow Orders" << endl;
        cout << "4. Transaction History of a Wallet" << endl;
        cout << "5. Block List" << endl;
        cout << "6. Block Details" << endl;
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

            // 1. Transactions already mined into blocks
            const Block* cur = c.genesis;
            while (cur) {
                for (int i = 0; i < cur->transactionCount; i++) {
                    if (cur->transactions[i].senderAddress == addr || cur->transactions[i].receiverAddress == addr) {
                        if (cur->transactions[i].senderAddress == COINBASE_ADDRESS)
                            cout << "Block " << cur->index << " | REWARD received | Amount: " << cur->transactions[i].amount << endl;
                        else
                            cout << "Block " << cur->index << " | TX #" << cur->transactions[i].id << " | " << cur->transactions[i].senderAddress << " -> " << cur->transactions[i].receiverAddress
                                << " | Amount: " << cur->transactions[i].amount << " | Fee: " << cur->transactions[i].fee
                                << " | Status: " << statusToText(cur->transactions[i].status) << endl;
                        shown++;
                    }
                }
                cur = cur->next;
            }

            // 2. Transactions still waiting in the mempool
            for (int i = 0; i < m.count; i++) {
                if (m.pendingTransactions[i].senderAddress == addr || m.pendingTransactions[i].receiverAddress == addr) {
                    cout << "Mempool | TX #" << m.pendingTransactions[i].id << " | " << m.pendingTransactions[i].senderAddress << " -> " << m.pendingTransactions[i].receiverAddress
                        << " | Amount: " << m.pendingTransactions[i].amount << " | Fee: " << m.pendingTransactions[i].fee
                        << " | Status: " << statusToText(m.pendingTransactions[i].status) << endl;
                    shown++;
                }
            }

            // 3. Escrow orders
            for (int i = 0; i < b.count; i++) {
                if (b.orders[i].studentAddress == addr || b.orders[i].outletAddress == addr || b.orders[i].deliveryAddress == addr) {
                    string role;
                    if (b.orders[i].studentAddress == addr) {
                        role = "Student";
                    }
                    else if (b.orders[i].outletAddress == addr) {
                        role = "Food Outlet";
                    }
                    else {
                        role = "Delivery Partner";
                    }
                    cout << "Escrow #" << b.orders[i].id << " | Role: " << role
                        << " | Food: " << b.orders[i].foodAmount << " | Delivery Fee: " << b.orders[i].deliveryFee
                        << " | Status: " << escrowStateToText(b.orders[i].state) << endl;
                    shown++;
                }
            }
            if (shown == 0) cout << "No transactions found for this wallet." << endl;
            break;
        }
        case 5: {
            cout << "Blocks in chain: " << c.chainLength << endl;
            const Block* cur = c.genesis;
            while (cur) {
                printf("Block #%d | Transactions: %d | Hash: %016llx\n", cur->index, cur->transactionCount, cur->hash);
                cur = cur->next;
            }
            break;
        }
        case 6: {
            int number;
            cout << "Enter block number (0 to " << c.chainLength - 1 << "): ";
            if (!readInt(number) || number < 0 || number >= c.chainLength) {
                cout << "Invalid block number." << endl;
                break;
            }
            const Block* cur = c.genesis;
            while (cur->index != number) {
                cur = cur->next;
            }
            cout << "\n===== Block " << cur->index << " =====" << endl;
            cout << "Timestamp: " << cur->timestamp << endl;
            printf("Previous hash: %016llx\n", cur->previousHash);
            printf("Merkle root:   %016llx\n", cur->merkleRoot);
            printf("Block hash:    %016llx\n", cur->hash);
            cout << "Nonce: " << cur->nonce << " | Difficulty: " << cur->difficulty << endl;
            if (!cur->data.empty()) cout << "Data: " << cur->data << endl;
            cout << "Transactions: " << cur->transactionCount << endl;
            for (int i = 0; i < cur->transactionCount; i++) {
                const Transaction& t = cur->transactions[i];
                if (t.senderAddress == COINBASE_ADDRESS)
                    cout << "  REWARD -> " << t.receiverAddress << " | Amount: " << t.amount << endl;
                else
                    cout << "  TX #" << t.id << ": " << t.senderAddress << " -> " << t.receiverAddress
                        << " | Amount: " << t.amount << " | Fee: " << t.fee << endl;
            }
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

// Prints wallet, mempool and escrow totals.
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

// Records why something was rejected.
void logRejection(string reason) {
    if (rejectedTotal < 100) {
        rejectedReasons[rejectedTotal] = reason;
    }
    rejectedTotal++;
}

// Prints the session summary.
void showSessionReport(Wallet wallets[], int walletCount, const Mempool& m, const EscrowBook& b) {
    cout << endl << "########## SESSION SUMMARY ##########" << endl;
    cout << "Blocks mined: " << blocksMined << endl;
    cout << "Transactions entered: " << transactionsEntered << endl;
    cout << "Transactions mined into blocks: " << transactionsMined << endl;
    cout << "Transactions waiting in mempool: " << m.count << endl;

    if (blocksMined > 0)
        cout << "Average mining time: " << (totalMiningTime / blocksMined) << " seconds" << endl;
    else
        cout << "Average mining time: no blocks mined" << endl;

    cout << "Total hash attempts: " << totalAttempts << endl;
    cout << "Total fees collected: " << totalFeesCollected << endl;

    cout << "Rejected (transactions and escrow orders): " << rejectedTotal << endl;
    if (rejectedTotal == 0) {
        cout << "  None" << endl;
    }
    else {
        for (int i = 0; i < rejectedTotal && i < 100; i++) {
            cout << "  " << (i + 1) << ". " << rejectedReasons[i] << endl;
        }
    }

    showStatistics(wallets, walletCount, m, b);     // richest wallet and escrow totals
}

// ===== FILE HANDLING =====
// Saves the whole state to a file, ending with a checksum.
bool saveData(const string& file, Wallet wallets[], int walletCount, const Mempool& m, int nextTransactionId, const EscrowBook& b, const Blockchain& c) {
    ostringstream out;              // build the whole file in memory first
    out.precision(15);

    out << "CAMPUSBITE_V3" << endl;
    out << walletCount << endl;
    for (int i = 0; i < walletCount; i++) {
        out << wallets[i].ownerName << endl;
        int flag = 0;
        if (wallets[i].blacklisted) flag = 1;
        out << wallets[i].privateKey << " " << wallets[i].publicKey << " "
            << wallets[i].address << " " << wallets[i].balance << " " << flag << endl;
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

    // the blockchain: one header line, one data line, then one line per transaction
    out << c.chainLength << endl;
    const Block* cur = c.genesis;
    while (cur) {
        out << cur->index << " " << cur->timestamp << " " << cur->previousHash << " "
            << cur->merkleRoot << " " << cur->nonce << " " << cur->difficulty << " "
            << cur->hash << " " << cur->transactionCount << endl;
        out << cur->data << endl;
        for (int i = 0; i < cur->transactionCount; i++) {
            const Transaction& t = cur->transactions[i];
            out << t.id << " " << t.senderAddress << " " << t.receiverAddress << " "
                << t.amount << " " << t.fee << " " << t.timestamp << " "
                << t.signature << " " << t.status << endl;
        }
        cur = cur->next;
    }

    // session counters, so the summary is still correct after loading
    out << blocksMined << " " << totalAttempts << " " << totalMiningTime << " "
        << totalFeesCollected << " " << transactionsEntered << " " << transactionsMined << " "
        << rejectedTotal << endl;
    for (int i = 0; i < rejectedTotal && i < 100; i++) out << rejectedReasons[i] << endl;

    // the last line is a checksum of everything above it
    ofstream fileOut(file.c_str());
    if (!fileOut) return false;
    fileOut << out.str() << "CHECKSUM " << hashString(out.str()) << endl;
    fileOut.close();
    return !fileOut.fail();
}

// True only if the last line matches the hash of everything before it.
bool checksumMatches(const string& file) {
    ifstream in(file.c_str());
    string line, body, last;
    bool first = true;
    while (getline(in, line)) {
        if (!first) body += last + "\n";
        last = line;
        first = false;
    }
    return last == "CHECKSUM " + to_string(hashString(body));
}

// Reads the wallet part of the file. Returns false if anything is wrong.
bool readWalletsFromFile(ifstream& in, Wallet tmpW[], int maxWallet, int& wc) {
    string line;
    if (!(in >> wc) || wc < 0 || wc > maxWallet) return false;
    getline(in, line);
    for (int i = 0; i < wc; i++) {
        string name;
        getline(in, name);
        if (name.empty()) return false;
        tmpW[i].ownerName = name;
        int flag = 0;
        if (!(in >> tmpW[i].privateKey >> tmpW[i].publicKey >> tmpW[i].address >> tmpW[i].balance >> flag)) return false;
        tmpW[i].blacklisted = (flag == 1);
        getline(in, line);
    }
    return true;
}

// Reads the mempool part of the file.
bool readMempoolFromFile(ifstream& in, Transaction tmpT[], int maxSize, int& tc) {
    if (!(in >> tc) || tc < 0 || tc > maxSize) return false;
    for (int i = 0; i < tc; i++) {
        if (!(in >> tmpT[i].id >> tmpT[i].senderAddress >> tmpT[i].receiverAddress >> tmpT[i].amount >> tmpT[i].fee
            >> tmpT[i].timestamp >> tmpT[i].signature >> tmpT[i].status)) return false;
        if (tmpT[i].status < PENDING || tmpT[i].status > REJECTED) return false;
    }
    return true;
}

// Reads the escrow part of the file.
bool readEscrowFromFile(ifstream& in, EscrowOrder tmpE[], int maxSize, int& ec, int& nextEsc, int& rejected) {
    if (!(in >> ec >> nextEsc >> rejected) || ec < 0 || ec > maxSize) return false;
    for (int i = 0; i < ec; i++) {
        if (!(in >> tmpE[i].id >> tmpE[i].studentAddress >> tmpE[i].outletAddress >> tmpE[i].deliveryAddress
            >> tmpE[i].foodAmount >> tmpE[i].deliveryFee >> tmpE[i].timestamp >> tmpE[i].state)) return false;
        if (tmpE[i].state < ESCROW_HELD || tmpE[i].state > ESCROW_REFUNDED) return false;
    }
    return true;
}

// Reads the blockchain part of the file into a temporary chain.
// If it returns false, the caller must free the half-built chain.
bool readChainFromFile(ifstream& in, Blockchain& temp) {
    string line;
    int blockTotal = 0;
    if (!(in >> blockTotal) || blockTotal < 1 || blockTotal > 100000) return false;
    getline(in, line);
    for (int i = 0; i < blockTotal; i++) {
        Block* blk = new Block();
        blk->transactions = nullptr;
        blk->transactionCount = 0;
        blk->next = nullptr;

        // link it into the temporary list first, so it is freed if anything fails
        if (temp.genesis == nullptr) temp.genesis = blk;
        else temp.latestBlock->next = blk;
        temp.latestBlock = blk;
        temp.chainLength++;

        int count = 0;
        if (!(in >> blk->index >> blk->timestamp >> blk->previousHash >> blk->merkleRoot
            >> blk->nonce >> blk->difficulty >> blk->hash >> count) || count < 0 || count > 1000) {
            printf("FAIL at block %d: unreadable block header (or wrong transaction count in the block before)\n", i);
            return false;
        }
        // a transaction line read as a header puts its timestamp where the difficulty should be
        if (i > 0 && (blk->difficulty < 0 || blk->difficulty > 16)) {
            printf("FAIL at block %d: transaction lines do not match the transaction count\n", i - 1);
            return false;
        }
        getline(in, line);              // rest of the header line
        getline(in, blk->data);         // the data line (can be empty)
        if (count > 0) blk->transactions = new Transaction[count];
        blk->transactionCount = count;
        for (int j = 0; j < count; j++) {
            if (!(in >> blk->transactions[j].id >> blk->transactions[j].senderAddress >> blk->transactions[j].receiverAddress
                >> blk->transactions[j].amount >> blk->transactions[j].fee >> blk->transactions[j].timestamp
                >> blk->transactions[j].signature >> blk->transactions[j].status)) {
                printf("FAIL at block %d: transaction line %d is unreadable or missing\n", i, j + 1);
                return false;
            }
        }
    }
    return true;
}

// Loads into temporary storage; replaces current data only if all checks pass.
bool loadData(const string& file, Wallet wallets[], int maxWallet, int& walletCount, Mempool& m, int& nextTransactionId, EscrowBook& b, Blockchain& c) {
    ifstream in(file.c_str());
    if (!in) return false;

    string line;
    getline(in, line);
    if (line != "CAMPUSBITE_V3") return false;

    // everything is read into temporary storage first
    Wallet* tmpW = new Wallet[maxWallet];
    Transaction* tmpT = new Transaction[m.maximumSize];
    EscrowOrder* tmpE = new EscrowOrder[b.maximumSize];
    int wc = 0, tc = 0, ec = 0, nextTx = 1, nextEsc = 1, rejected = 0;
    bool ok = true;

    if (!readWalletsFromFile(in, tmpW, maxWallet, wc)) ok = false;
    if (ok && !readMempoolFromFile(in, tmpT, m.maximumSize, tc)) ok = false;
    if (ok && !(in >> nextTx)) ok = false;
    if (ok && !readEscrowFromFile(in, tmpE, b.maximumSize, ec, nextEsc, rejected)) ok = false;

    // the blockchain is read into a temporary list
    Blockchain temp;
    temp.genesis = nullptr;
    temp.latestBlock = nullptr;
    temp.chainLength = 0;
    temp.difficulty = c.difficulty;
    temp.miningReward = c.miningReward;
    if (ok && !readChainFromFile(in, temp)) ok = false;

    // session counters
    int mined = 0, entered = 0, inBlocks = 0, rejCount = 0;
    long attempts = 0;
    double mineTime = 0, fees = 0;
    string reasons[100];
    if (ok && !(in >> mined >> attempts >> mineTime >> fees >> entered >> inBlocks >> rejCount)) ok = false;
    if (ok) {
        getline(in, line);
        for (int i = 0; i < rejCount && i < 100; i++) getline(in, reasons[i]);
    }

    // the loaded chain must pass verification (this reports the exact block)
    if (ok && !verifyChain(temp, tmpW, wc)) ok = false;

    // catches edits outside the block checks, e.g. balances or a deleted last block
    if (ok && !checksumMatches(file)) {
        cout << "FAIL: saved file was edited (checksum mismatch in wallets, mempool, escrow, "
             << "counters or number of blocks)" << endl;
        ok = false;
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
        blocksMined = mined;
        totalAttempts = attempts;
        totalMiningTime = mineTime;
        totalFeesCollected = fees;
        transactionsEntered = entered;
        transactionsMined = inBlocks;
        rejectedTotal = rejCount;
        for (int i = 0; i < 100; i++) rejectedReasons[i] = reasons[i];

        freeChain(c);                   // throw away the old chain, use the loaded one
        c.genesis = temp.genesis;
        c.latestBlock = temp.latestBlock;
        c.chainLength = temp.chainLength;
    }
    else {
        freeChain(temp);                // throw away the half-built list
    }

    delete[] tmpW;
    delete[] tmpT;
    delete[] tmpE;
    return ok;
}

// ===== DEMOS AND SAMPLE DATA =====
// Compares the hashes of two texts bit by bit.
void showAvalancheDemo() {
    string a, b;
    cout << "Enter first text (example: C4-Biryani-Rs.500): ";
    getline(cin, a);
    cout << "Enter second text (example: C4-Biryani-Rs.501): ";
    getline(cin, b);

    unsigned long long hashA = hashString(a);
    unsigned long long hashB = hashString(b);

    cout << "Hash of first text:  " << hashA << endl;
    cout << "Hash of second text: " << hashB << endl;

    if (hashA == hashB)
        cout << "The hashes are the same." << endl;
    else
        cout << "The hashes are different." << endl;

    // count how many of the 64 bits are different
    unsigned long long x = hashA;
    unsigned long long y = hashB;
    int differentBits = 0;
    for (int i = 0; i < 64; i++) {
        if (x % 2 != y % 2) {
            differentBits++;
        }
        x = x / 2;
        y = y / 2;
    }
    cout << "Bits that are different: " << differentBits << " out of 64" << endl;
    cout << "Percentage different: " << (differentBits * 100 / 64) << "%" << endl;
}
// Creates eight demo wallets.
void addSampleData(Wallet wallets[], int& walletCount, int maxWallet) {
    string name;

    name = "Ali";
    createWallet(wallets, walletCount, maxWallet, name, 1000);
    name = "Sara";
    createWallet(wallets, walletCount, maxWallet, name, 1000);
    name = "Hamza";
    createWallet(wallets, walletCount, maxWallet, name, 800);

    name = "C4 Cafeteria";
    createWallet(wallets, walletCount, maxWallet, name, 0);
    name = "Biryani Corner";
    createWallet(wallets, walletCount, maxWallet, name, 0);

    name = "Ahmed";
    createWallet(wallets, walletCount, maxWallet, name, 0);
    name = "Bilal";
    createWallet(wallets, walletCount, maxWallet, name, 0);

    name = "Miner";
    createWallet(wallets, walletCount, maxWallet, name, 0);

    cout << "Sample wallets added. Choose option 4 to see their addresses." << endl;
}
