# Interprocess Communication in C

[Русский](README.md) · **English**

Operating Systems Assignment No. 2 by Artem Samsonov.

These Linux implementations show how processes exchange messages and synchronize with shared memory, semaphores, and queues. There are separate directories for the [System V](9) and [POSIX](10) message queue implementations.

## Variant 27: The Valentine's Day Problem

### Problem

A student has N admirers and traditionally spends Valentine's Day with one of them. Nobody knows the winner in advance. In the morning, each admirer sends a card proposing a date. The student chooses the best proposal, accepts it, and declines the rest.

### Requirements

Implement a client–server model with busy waiting. An admirer receives a reply after all clients have submitted their requests and the student has chosen a proposal.

### Implementations

#### 4–5 Points

1. Named POSIX semaphores
2. Shared memory for proposals
3. One student process and multiple admirer processes
4. Collection of all proposals
5. Selection of the best proposal
6. Independent output from each process

#### 6–7 Points

1. Unnamed POSIX semaphores in shared memory
2. Semaphore initialization inside shared memory
3. Improved process synchronization
4. More efficient memory use

#### 8 Points

1. System V semaphores
2. System V shared memory
3. Improved error handling
4. More reliable synchronization
5. Processes can start independently

### Project Structure

```
.
├── 4-5/                    # Named POSIX semaphores
│   ├── main.c
│   ├── shared_mem.h
│   └── run.sh
├── 6-7/                    # Unnamed POSIX semaphores
│   ├── main.c
│   ├── shared_mem.h
│   └── run.sh
└── 8/                      # System V IPC
    ├── main.c
    ├── shared_mem.h
    └── run.sh
```

### Run

For each version:

```bash
cd <version>    # for example, cd 4-5
chmod +x run.sh
./run.sh
```

### Example Output

Translated from the program's Russian output.

```text
Memory and semaphores initialized.
The student is waiting for Valentine cards...
Admirer 1 is preparing a card...
Admirer 2 is preparing a card...
Admirer 3 is preparing a card...
Admirer 4 is preparing a card...
Admirer 5 is preparing a card...
Admirer 1 sent a proposal (score: 85)
Admirer 2 sent a proposal (score: 67)
Admirer 3 sent a proposal (score: 92)
Admirer 4 sent a proposal (score: 73)
Admirer 5 sent a proposal (score: 45)
The student chose admirer 3!
```

### Implementation Details

1. Each admirer generates a random proposal score from 1 to 100.
2. The student waits for all proposals.
3. The student selects the proposal with the highest score.
4. Each version uses a different semaphore type.
   - 4–5 points: named POSIX semaphores.
   - 6–7 points: unnamed POSIX semaphores in shared memory.
   - 8 points: System V semaphores.
5. The program handles interrupts from `Ctrl+C`.
6. The program releases resources on exit.
