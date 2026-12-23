# CampusBite Blockchain Simulator

NUSTPanda is our food delivery app idea; CampusBite Chain is the blockchain behind it; Foodies is our team.

A console-based blockchain simulator in C++ that creates wallets, signs and queues transactions, mines blocks with proof-of-work, and verifies the whole chain, including detection of tampering. It models a campus food-delivery payment system where students pay food outlets and delivery partners through a custom blockchain with an escrow mechanism. No classes, no external libraries.

**Team Foodies:** Mustafa Asim, Uzair Hassan Farooq, Muhammad Daud

**Git repository:** https://github.com/uziii76/Semester-Project-FOCP

---

## 1. Chain Identity

| Part | Our choice |
|------|-----------|
| **Theme** | Campus food-token economy. Students pay food outlets and delivery partners for orders on the chain. |
| **Hash design** | Custom 64-bit hash (`hashString`) seeded from the team's roll numbers: 588839, 594915, 597972. Different seeds give different hashes for the same input. |
| **Genesis block** | `Team: Foodies \| Members: Mustafa Asim; Uzair Hassan Farooq; Muhammad Daud \| Message: Good food. Fair delivery. Trusted transactions.` Changing one character breaks the whole chain. |
| **Rule twist** | **Smart rules**: escrow release (funds held until delivery is confirmed, or refunded) and an admin blacklist of wallets. |

Default settings: difficulty 3, mining reward 10, mempool capacity 50, up to 100 wallets and 100 escrow orders.

## 2. Features

- Wallets with a private/public key pair and a hashed address; search by name or address.
- Toy digital signatures: signed with the private key, verified with the public key.
- Transaction validation (positive amount, existing and different sender/receiver, sufficient balance, not blacklisted) and a mempool mined **highest fee first**.
- Merkle root per block; an odd number of transactions is handled by **duplicating the last hash**.
- Proof-of-work mining showing nonce, attempts and time taken; the miner gets a coinbase reward plus collected fees.
- Escrow orders: Student → Escrow → Food Outlet + Delivery Partner, or refund.
- Chain verification covering hash recomputation, previous-hash links, proof-of-work, Merkle root, signatures, double-spends and negative balances. It reports the exact block and reason of the first failure.
- Tamper demo, chain explorer, statistics and session report, save/load, avalanche demo.
- Linked list of dynamically allocated blocks; all memory is freed on exit.

## 3. Compile and Run

Requires any C++11 (or newer) compiler.

```bash
g++ -std=c++11 "Semester Project FOCP.cpp" -o campusbite
./campusbite
```

**Visual Studio:** create an empty C++ console project, add the `.cpp` file and press Ctrl+F5.
**VS Code:** install the C/C++ extension, build with `Ctrl+Shift+B` (the task is in `.vscode/tasks.json`) and run `campusbite` in the terminal.

Saved data goes to `campusbite_data.txt` in the working directory.

## 4. Menu Guide

| # | Option | What it does |
|---|--------|--------------|
| 1 | Create Wallet | Name and starting balance; generates keys and address |
| 2 / 3 | Find Wallet by Name / Address | Shows name, address and balance |
| 4 | Show Wallets | Lists all wallets (blacklisted ones are marked) |
| 5 | Create Transaction | Sender, receiver, amount, fee; validated, signed, queued |
| 6 | Show Mempool | Pending transactions |
| 7 | Mine Block | Mines the mempool into a block for a chosen miner |
| 8 | Show Blockchain | Every block and transaction |
| 9 | Verify Blockchain | Runs all chain checks |
| 10 | Create Escrow Order | Locks student funds (food + delivery fee) |
| 11 | Confirm Delivery | Releases funds to outlet and delivery partner |
| 12 | Cancel Escrow Order | Refunds the student |
| 13 | Show Escrow Orders | All orders and their state |
| 14 | Chain Explorer | Balances, mempool, escrow, wallet history, block list and details |
| 15 | Statistics Summary | Session report |
| 16 / 17 | Save / Load Data | Whole state to/from file; loaded chain is verified |
| 18 | Tamper Demo | Corrupts data, shows the verifier catching it, then restores it |
| 19 | Admin (Blacklist) | Password protected |
| 20 | Avalanche Demo | Compares two hashes bit by bit |
| 21 | Load Sample Data | Adds 8 demo wallets |
| 0 | Exit | Prints the session summary and frees memory |

Admin password: `foodies123`.

## 5. Sample Session

Addresses are generated from random keys, so yours will differ. `<X>` means "the address of X from option 4".

```
21                      Load sample wallets (Ali, Sara, Hamza, C4 Cafeteria,
                        Biryani Corner, Ahmed, Bilal, Miner)
4                       Note down the addresses

5                       Create transaction
  Sender: <Ali>  Receiver: <Sara>  Amount: 100  Fee: 5
  -> Transaction queued.

10                      Create escrow order
  Student: <Sara>  Outlet: <C4 Cafeteria>  Delivery: <Ahmed>
  Food: 500  Delivery fee: 50
  -> Escrow order #1 created. 550 reserved ... Escrow record queued for mining.

7                       Mine block (miner: <Miner>)
  -> mined block 1: nonce=... attempts=... time=...s hash=...
  -> Miner (Miner) rewarded 15 (reward 10 + fees 5)

11                      Confirm delivery for order 1 (answer 1 = Yes)
  -> Delivery confirmed. 500 released to C4 Cafeteria and 50 to Ahmed.
7                       Mine again to record the release on the chain

9                       -> OK: chain valid (3 blocks)
18                      Tamper demo, option 1 (change an amount), block 1, tx 1
  -> FAIL at block 1: stored hash does not match recomputed hash
  -> Original value put back. Verifying again: OK: chain valid
16                      Save data   (later: 17 to load it back)
0                       Exit and view the session summary
```

## 6. How It Works

**Hash.** Characters are mixed into two seeded 64-bit states using xor, multiply and rotate, then combined with a final avalanche mix. The same input always gives the same output, and a one-character change flips roughly half the bits (see option 20).

**Keys and signatures.** Private key = random 4-digit number, public key = private × 3, address = hash of the public key. A signature is the hash of (transaction hash + private key); verification recomputes it using public ÷ 3. This is a simplified scheme for learning, not real cryptography.

**Transaction life.** Created → validated → signed and signature checked → mempool (Pending) → re-validated at mining, balances updated → in a block (Confirmed). Failures are marked Rejected and logged with the reason.

**Mining.** The block hash must be below `16^(16 - difficulty)`. The block contains the coinbase reward first, then the transactions in fee order.

**Escrow.** Order creation deducts the funds from the student at once and queues a signed Student → Escrow record. Confirm or cancel queues Escrow → Outlet/Delivery or Escrow → Student records. Escrow uses the reserved address `1`, and coinbase and escrow release/refund records carry no signature (the Student → Escrow record is signed by the student).

**Verification.** `verifyChain` walks the chain and fails on the first problem it finds, reporting the block and the reason. It also checks that every record is Confirmed, that unsigned records have no signature and that no non-reward ID appears twice. The tamper demo (option 18) modifies a value, runs verification, then restores the original.

**Save file.** Header `CAMPUSBITE_V3`, then wallets, mempool, escrow orders, every block, the session counters and a checksum line. On load, data is read into temporary storage, the chain is verified and the checksum is compared; if either fails, current data stays unchanged. Block edits are reported with the block number; edits elsewhere (balances, mempool, escrow, deleted blocks) are reported as a checksum mismatch. Files saved by the older `V2` format cannot be loaded. The checksum stops hand edits, but is not real security: someone with the source code could recompute it.

## 7. Code Layout

One source file, divided into sections: data structures, constants, prototypes, `main`, hashing, menu and input, wallets, transactions, mempool, blockchain and mining, verification and tamper demo, escrow, admin, explorer and statistics, file handling, demos and sample data.

## 8. Limitations

- Toy cryptography with small keys; the admin password is hard-coded.
- Numeric input accepts digits and one decimal point only (no negatives or scientific notation).
- Fixed capacities: 100 wallets, 50 mempool transactions, 100 escrow orders.
