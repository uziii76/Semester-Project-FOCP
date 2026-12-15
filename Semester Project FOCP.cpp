#include <iostream>
#include<string>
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
unsigned long long hashString(const string& input);
bool createWallet(Wallet wallets[], int&, int, string&, int);
int findWalletByName();
int findWalletByAddress();
void showWallet();
void showMenu();

int main()
{
    int choice;
    const int maxWallet = 100;
    Wallet wallets[maxWallet];
    int walletCount;
    int startBalance;
    string name;



    while (true) {
        showMenu();
        if (!(cin >> choice)) {           // user typed letters
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Please enter a number." << endl;
            continue;                     // go back to the top of the loop
        }

        switch (choice) {
        case 1:
            cout << "Enter Name: ";
            cin >> name;
            cout << "Starting Balance: ";
            cin >> startBalance;
            createWallet(wallets, &walletCount, maxWallet, &name, startBalance);
            break;
        case 2:
            //findWalletByName();
            break;
        case 3:
            //findWalletByAddress();
            break;
        case 4:
            //showWallet();
            break;
        default:
            cout << "Invalid Input!" << endl;
            break;
        }

    }


    return 0;
}
unsigned long long hashString(const string& s) {
    unsigned long long h = 0;
    for (char c : s) h = h * 31 + c;
    return h;
}
void showMenu() {
    cout << "Enter your choice" << endl;
    cout << "1. Create Wallet" << endl;
    cout << "2. Find Wallet by Name" << endl;
    cout << "3. Find Wallet by Name" << endl;
    cout << "4. Show Wallets" << endl;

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
    Wallet w;

    w.ownerName = name;
    w.privateKey = rand() % 20;
    w.publicKey = w.privateKey * 3;
    w.address = 2; //hash
    w.balance = startBalance;
    wallets[walletCount++] = w;
    return true;
}
int findWalletByName();
int findWalletByAddress();
void showWallet();