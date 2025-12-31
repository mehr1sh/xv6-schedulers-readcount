# XV6 Operating System Extensions: Process Schedulers & System Call Tracking

A custom extension of the **XV6 teaching operating system** that adds a read operation counter system call and implements three different process scheduling algorithms (FCFS, CFS, and MLFQ).

## Quick Summary

This project extends XV6 with:
- **getreadcount syscall**: Tracks all file read operations system-wide since boot
- **FCFS Scheduler**: First-Come-First-Served (simple, non-preemptive)
- **CFS Scheduler**: Completely Fair Scheduler (Linux-inspired, priority-aware)
- **MLFQ Scheduler**: Multi-Level Feedback Queue (advanced, priority queues)

Perfect for learning how operating systems manage processes and system resources!

---

## What's Inside?

### System Call: getreadcount
A **kernel-level system call** that counts every file read operation across all running processes since the system booted.

**How it works:**
- A global 64-bit counter (`globalreadcount`) increments inside the kernel's `sys_read()` function
- Every call to `read()` increments the counter (successful or not)
- User programs call `getreadcount()` to retrieve the current count
- **Syscall Number**: 22

**Why it matters:**
- Teaches how kernel tracks system-wide events
- Demonstrates communication between user space and kernel space
- Shows how to add custom system calls to operating systems

### Three Process Schedulers

Schedulers decide which process runs next. This project includes three different strategies:

#### 1 **FCFS (First-Come-First-Serve)**
- **How**: Processes run in creation order (earliest process first)
- **Non-preemptive**: Once a process starts, it runs until completion
- **Pros**: Simple, minimal overhead
- **Cons**: Poor responsiveness, later processes can starve

#### 2 **CFS (Completely Fair Scheduler)**
- **How**: Tracks each process's "virtual runtime" (CPU time weighted by priority)
- **Fair**: Processes with equal priority get equal CPU time
- **Priority-aware**: Supports nice values (-20 to +19) like Linux
- **Dynamic**: Time slices adjust based on number of runnable processes
- **Pros**: Excellent fairness, responsive, supports priority
- **Cons**: More complex, higher overhead

#### 3 **MLFQ (Multi-Level Feedback Queue)**
- **How**: Sorts processes into 4 priority queues (0=highest, 3=lowest)
- **Queue Time Slices**:
  - Queue 0: 1 tick (highest priority, most responsive)
  - Queue 1: 4 ticks
  - Queue 2: 8 ticks
  - Queue 3: 16 ticks (lowest priority)
- **Demotion**: Processes using full time slice drop to lower queue
- **Boost**: All processes return to Queue 0 every 48 ticks (prevents starvation)
- **Pros**: Very responsive, prevents starvation, balances fairness and speed
- **Cons**: Highest overhead due to queue management

---

## Quick Start

### Prerequisites
- **Linux/Ubuntu system** (recommended)
- **QEMU** (emulator for running XV6)
- **gcc, Make, and build tools**
- **Git**

### Installation

**1. Clone the official XV6 repository:**
```bash
git clone git://gitee.com/mit-pdos/xv6-public.git xv6-project
cd xv6-project
```

**2. Copy the patch file:**
```bash
cp /path/to/xv6_modifications.patch .
```

**3. Apply the patch:**
```bash
git apply xv6_modifications.patch
```
OR if using patch command:
```bash
patch -p1 < xv6_modifications.patch
```

**4. Verify the patch applied correctly:**
```bash
ls user/readcount.c user/schedulertest.c  # Should exist
```

---

## 🔧 How to Run

### Build and Run with Default Scheduler
```bash
make clean
make qemu
```

### Run with Specific Scheduler

#### FCFS (First-Come-First-Serve)
```bash
make clean
make SCHEDULER=FCFS qemu
```

#### CFS (Completely Fair Scheduler)
```bash
make clean
make SCHEDULER=CFS qemu
```

#### MLFQ (Multi-Level Feedback Queue)
```bash
make clean
make SCHEDULER=MLFQ qemu
```

### Inside QEMU XV6 Shell

**Test the getreadcount syscall:**
```
$ readcount
Testing getreadcount System Call
Initial read count: 0
Read 100 bytes from file
Final read count: 1
Increase in read count: 1
SUCCESS getreadcount is working correctly!
```

**Test the scheduler with CPU workload:**
```
$ schedulertest cpu
Scheduler Test
[Scheduler debug output showing scheduling decisions]
Test complete
```

**Exit QEMU:**
```
$ exit
```
Then press `Ctrl+A` followed by `X` to quit QEMU.

---

## What Gets Modified?

The patch file modifies these XV6 kernel files:

| File | Changes |
|------|---------|
| `kernel/syscall.h` | Adds syscall #22 for `SYS_getreadcount` |
| `kernel/syscall.c` | Registers the syscall handler |
| `kernel/sysproc.c` | Implements `sys_getreadcount()` and global read counter |
| `kernel/sysfile.c` | Increments counter in `sys_read()` |
| `kernel/proc.h` | Adds scheduling fields to process struct |
| `kernel/proc.c` | Implements three schedulers (FCFS, CFS, MLFQ) |
| `Makefile` | Adds `SCHEDULER` compilation flag |
| `user/readcount.c` | Test program for getreadcount syscall |
| `user/schedulertest.c` | Test program for scheduler behavior |

---

## Understanding the Code

### getreadcount Implementation

**Global Counter (kernel/sysproc.c):**
```c
uint64 globalreadcount = 0;  // Tracks all read() syscalls

uint64 sys_getreadcount(void) {
    return globalreadcount;
}
```

**Increment on Every Read (kernel/sysfile.c):**
```c
uint64 sysread(void) {
    // ... 
    globalreadcount++;  // Increment counter
    // ... process read operation
}
```

**User-Space Call (user/readcount.c):**
```c
int count = getreadcount();  // Calls syscall #22
```

### Scheduler Framework

Each scheduler is compiled conditionally using `#ifdef SCHED_FCFS`, `#ifdef SCHED_CFS`, etc.

**Common Process Fields (kernel/proc.h):**
```c
struct proc {
    uint64 ctime;        // Creation time (for FCFS)
    uint64 vruntime;     // Virtual runtime (for CFS)
    int nice;            // Priority level (for CFS/MLFQ)
    uint64 weight;       // Scheduling weight
    int queue;           // MLFQ queue level
    uint64 timeslice;    // Current time slice
    // ... other fields
};
```

**Build-Time Selection:**
```bash
# Choose one scheduler at compile time
make SCHEDULER=FCFS qemu   # Enables #define SCHED_FCFS
make SCHEDULER=CFS qemu    # Enables #define SCHED_CFS
make SCHEDULER=MLFQ qemu   # Enables #define SCHED_MLFQ
```

---

## Performance Comparison

| Metric | FCFS | CFS | MLFQ |
|--------|------|-----|------|
| **Responsiveness** | Poor | Good | Excellent |
| **Fairness** | None | Excellent | Good |
| **CPU Throughput** | Highest | Good | Lower |
| **Code Complexity** | Simple | Medium | Complex |
| **Starvation Risk** | High | Prevented | Prevented |

**When to use each:**
- **FCFS**: Batch processing, learning OS basics
- **CFS**: Multi-priority workloads, fair resource sharing
- **MLFQ**: Interactive systems, responsive to user input

---

## 🔍 Debugging & Observation

### Scheduler Debug Output

When running tests, you'll see debug messages showing scheduler decisions:

**FCFS Output:**
```
FCFS Scheduling PID 3 ctime 100
FCFS Scheduling PID 4 ctime 101
```

**CFS Output:**
```
CFS PID 3 vRuntime 1024 TimeSlice 48
CFS PID 4 vRuntime 2048 TimeSlice 48
```

**MLFQ Output:**
```
MLFQ Scheduling PID 3 from queue 0 time slice 1
MLFQ Demoting PID 3 from queue 0 to queue 1
MLFQ Priority boost - moving all processes to queue 0
```

### How to Observe Different Behavior

1. **Run multiple processes simultaneously:**
   ```
   $ schedulertest cpu &
   $ schedulertest cpu &
   ```

2. **Look for debug output patterns:**
   - FCFS: Sequential PID execution
   - CFS: Similar vruntime values, fair distribution
   - MLFQ: Queue demotions and periodic boosts

---

## Troubleshooting

### Build Fails with "SCHEDULER not defined"
**Solution:** Make sure you're using `make SCHEDULER=FCFS` (or CFS/MLFQ), not just `make`.

### QEMU Doesn't Start
**Solution:** Install QEMU:
```bash
sudo apt-get install qemu-system-x86
```

### readcount Reports "0" Read Count
**Solution:** The counter tracks read syscalls specifically. Make sure you're using actual file reads, not memory-mapped I/O.

### Permission Issues on Linux
**Solution:** Run with `sudo` if needed:
```bash
sudo make SCHEDULER=FCFS qemu
```

---

## Project Structure

```
xv6-project/
├── README.md
├── readcount.c
├── report.md
└── xv6_modifications.patch 
```

---

## Further Reading

**To understand process scheduling better:**
- Linux CFS Scheduler: https://www.kernel.org/doc/Documentation/scheduler/sched-design-CFS.txt
- Operating Systems: Three Easy Pieces (OSTEP): https://pages.cs.wisc.edu/~remzi/OSTEP/
- XV6 Documentation: https://pdos.csail.mit.edu/6.1810/2023/xv6-book-riscv-rev3.pdf

**To learn more about system calls:**
- Understanding Linux Syscalls
- XV6 Source Code Comments and Documentation

---

## Key Takeaways

| Concept | XV6 Default | Your Extension |
|---------|-------------|-----------------|
| Scheduling | Round-robin (fixed) | **3 Selectable Strategies** |
| Read Tracking | Per-process | **Global System-Wide Counter** |
| Priority Support | Limited | **Full Nice Value Support** |
| Responsiveness | Moderate | **Highly Configurable** |

---
This project is ideal for:
- Operating Systems university courses
- 💼 Understanding kernel development
- 🔍 Learning process management internals
- 🚀 Building foundation for OS research

Happy coding! 🚀
