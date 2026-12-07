# Banking Transaction Processing System

A multithreaded client–server banking system in C++ using TCP sockets. The server handles concurrent client connections — each on its own thread — with mutex-protected account operations and file-backed persistence.

## Architecture

```
 ┌─────────────┐  TCP :8080   ┌──────────────────────────────────┐
 │   client    │ ───────────► │            server                │
 │ (client.cpp)│ ◄─────────── │                                  │
 └─────────────┘  text cmds  │  thread 1 ──┐                    │
                              │  thread 2 ──┼──► Bank (mutex) ──► accounts.dat
 ┌─────────────┐              │  thread N ──┘                    │
 │   client N  │ ───────────► │                                  │
 └─────────────┘              └──────────────────────────────────┘
```

- **Thread-per-connection** — each accepted client runs in a detached `std::thread`
- **`std::mutex`** on every Bank operation — balance reads/writes are serialised; no torn updates under concurrent load
- **File persistence** — accounts written to `accounts.dat` after every mutation; server reloads on restart. Persisted balances retain the full precision of the in-memory value. The demonstration uses binary floating point and stores transaction history in memory
- **Text protocol over TCP** — newline-delimited commands, easy to test with `nc` or `telnet`

## Build

```bash
make          # builds ./server and ./client
make clean    # removes binaries and data file
```

Requires a C++17-capable compiler (`g++ 7+` or `clang++ 5+`).

## Run

**Terminal 1 — start the server:**
```bash
./server
# [12:00:00] bank loaded — data file: accounts.dat
# [12:00:00] listening on port 8080
```

**Terminal 2 — start a client:**
```bash
./client              # connects to 127.0.0.1:8080
./client 192.168.1.x  # remote host
```

## Commands

| Command | Description |
|---|---|
| `OPEN <fname> <lname> <balance>` | Open a new account (min balance 500) |
| `BALANCE <id>` | Check balance |
| `DEPOSIT <id> <amount>` | Deposit funds |
| `WITHDRAW <id> <amount>` | Withdraw (min balance enforced) |
| `TRANSFER <from> <to> <amount>` | Transfer between accounts (atomic) |
| `HISTORY <id>` | Print transaction history |
| `CLOSE <id>` | Close and remove account |
| `LIST` | List all accounts |
| `QUIT` | Disconnect |

You can also test with `nc`:
```bash
nc 127.0.0.1 8080
OPEN Alice Smith 1000
DEPOSIT 1000 500
BALANCE 1000
```

## Concurrency design

The `Bank` class holds a single `std::mutex mu_`. Every public method acquires `std::lock_guard<std::mutex>` before touching the accounts map or writing to disk. Transfers lock once for both the debit and credit — no partial state is ever visible to another thread.

```
TRANSFER from=A to=B amount=X:
  lock mu_
    check A balance >= X + MIN_BALANCE
    debit A, credit B
    flush to disk
  unlock mu_
```

## Test

```bash
make && scripts/concurrency_test.sh   # 20 clients x 50 deposits into one account; balance must be exact (runs in CI)
```

```bash
python3 scripts/persistence_test.py   # precision across restart and rejected transfers (runs in CI)
```

## Tech

C++17 · POSIX TCP sockets · `std::thread` · `std::mutex` · `std::map` · File I/O
