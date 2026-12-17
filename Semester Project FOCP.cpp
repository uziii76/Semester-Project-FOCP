#include <iostream>
#include<string>
#include <cctype>
#include <ctime>
#include <cstdlib>
#include <cstdio>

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

static const long long ID1 = 588839;
static const long long ID2 = 594915;
static const long long ID3 = 597972;
static const long long SEED1 = (ID1 * ID2) ^ (ID3 * 1000003ULL);
static const long long SEED2 = (ID1 + ID2 + ID3) * 0x9E3779B97F4A7C15ULL;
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
            verifyChain(chain);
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
    t.amount += 1;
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
            cout << " | Amount : " << m.pendingTransactions[i].amount << " | Fee: "<< m.pendingTransactions[i].fee << " | Status: " << statusToText(m.pendingTransactions[i].status);
            cout << " | Signature: " << m.pendingTransactions[i].signature;
            cout <<endl;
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
unsigned long long hashTransaction(const Transaction& t){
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
unsigned long long signTransaction(const Transaction& t, unsigned long long privateKey){
    return hashString((to_string(hashTransaction(t))) + "|" + to_string(privateKey));
}
bool verifySignature(const Transaction& t, unsigned long long publicKey){
    if(publicKey % 3 != 0){
        return false;
    }
    unsigned long long privateKey = publicKey / 3;
    return t.signature == signTransaction(t,privateKey);
}
