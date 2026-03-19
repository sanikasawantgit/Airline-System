# Airline Flight Scheduling System (Linux IPC Project)

##  Project Overview

This project simulates an Airline Flight Scheduling System using Linux system calls and POSIX APIs.
It demonstrates process management, inter-process communication (IPC), multithreading, synchronization, and file handling.

The system consists of a central controller, multiple flight processes, and a logger process.

---

##  Objectives

* Understand Linux system calls
* Implement IPC mechanisms
* Handle multiple processes and threads
* Ensure synchronization using semaphores and mutex
* Maintain logs using file operations

---

## Architecture

### Components:

1. **Controller (main.c)**

   * Creates shared memory and semaphore
   * Spawns flight and logger processes
   * Displays flight status

2. **Flight Process (flight.c)**

   * Each flight runs as a separate process
   * Uses threads:

     * Thread 1 → Updates delay & gate
     * Thread 2 → Updates status
   * Uses semaphore + mutex for synchronization

3. **Logger Process (logger.c)**

   * Reads logs from pipe
   * Writes logs to file (`flight_log.txt`)
   * Updates header using `lseek()`

---

## System Calls Used

### File I/O

* `open()`, `write()`, `lseek()`, `close()`

### Process Control

* `fork()`, `exec()`, `wait()`

### IPC Mechanisms

* Pipe → Controller → Logger communication
* Shared Memory → Flight data sharing
* Semaphore → Process synchronization

### Threads

* `pthread_create()`, `pthread_join()`
* `pthread_mutex_lock()` / `unlock()`

### Signals

* `SIGINT` → graceful shutdown
* `SIGUSR1` → custom signal handling

---

##  Data Flow

Controller → Shared Memory ← Flight Processes
Controller → Pipe → Logger → File

---

##  Project Structure

```
Airline-System/
│── main.c
│── flight.c
│── logger.c
│── common.h
│── Makefile
│── README.md
```

---

##  How to Build

```bash

make all
```

---

## How to Run

```bash

make run
```

---

## Testing

### Normal Run

* Displays flight updates in real-time
* Logs stored in `flight_log.txt`

### Signal Test

Press:

```bash
Ctrl + C
```

✔ Cleans shared memory
✔ Removes semaphore
✔ Exits safely

---

##  Sample Output

```
--- Flight Status Board ---
Flight 1 | Gate 1 | Delay 3 | Status: On Time
Flight 2 | Gate 2 | Delay 7 | Status: Delayed
```

---

##  Learning Outcomes

* Practical understanding of IPC
* Process and thread synchronization
* Real-time system simulation
* Debugging concurrent systems

---

##  Notes

* No hardware is used (simulation-based)
* Random values simulate real-world behavior

---

##  Author

Sanika S Sawant
