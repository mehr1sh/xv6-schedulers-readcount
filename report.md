# XV6 Mini-Project Report

## Introduction

This assignment involved extending the XV6 operating system with a custom system call and implementing multiple process scheduling algorithms. The main objectives were to:

- **Implement a system call** `getreadcount()` that tracks the total number of read operations across all processes since boot
- **Design and implement three different scheduling policies**: First Come First Serve (FCFS), Completely Fair Scheduler (CFS), and Multi-Level Feedback Queue (MLFQ)
- **Create comprehensive test programs** to validate functionality and analyze performance characteristics

Working on this project gave me hands-on experience with kernel development, system call implementation, and the intricate details of process scheduling in operating systems. It was challenging but really helped me understand how these core OS components actually work under the hood.

---

## System Call Implementation

### Design Approach

I implemented `getreadcount()` as a simple monitoring system call that maintains a global counter for read operations. The design involved several key components:

**Global Counter**: I added a 64-bit global variable `global_read_count` in `sysproc.c` to track all read operations. Using a 64-bit counter essentially eliminates overflow concerns in practical scenarios.

**Read Interception**: The key insight was to increment this counter in `sys_read()` function in `sysfile.c`. I placed the increment right at the beginning of the function, so every read system call - regardless of success or failure - gets counted. This seemed like the most accurate approach since the assignment asked for tracking read operations, not just successful reads.

**System Call Integration**: I assigned syscall number 22 to `SYS_getreadcount` in `syscall.h`, added the function prototype to the syscall table in `syscall.c`, and implemented the actual syscall handler `sys_getreadcount()` that simply returns the current counter value.

### Testing and Validation

I created a test program `readcount.c` that follows a straightforward validation approach:
1. Query initial read count
2. Perform a controlled 100-byte file read operation
3. Query final read count
4. Verify the count increased appropriately

The test consistently showed the expected behavior - the read count increased by exactly 1 after each read operation, confirming that our kernel-level tracking was working correctly.

---

## Scheduler Implementations

I extended the process control block in `proc.h` with additional scheduling fields including creation time (`ctime`), nice values, virtual runtime (`vruntime`), queue information, and timing statistics. This gave each scheduler access to the data it needed.

### First Come First Serve (FCFS)

FCFS was the most straightforward to implement. The scheduler scans all runnable processes and selects the one with the earliest creation time (`ctime`). I initialize `ctime` in `allocproc()` using the global `ticks` counter, ensuring processes get a timestamp when they're created.

The implementation iterates through the process table, finds the runnable process with minimum `ctime`, and runs it to completion. **This is non-preemptive scheduling at its simplest.**

During testing, FCFS showed the expected behavior - processes ran strictly in creation order. However, this led to obvious problems with long-running processes blocking newer ones, and overall system responsiveness was poor.

### Completely Fair Scheduler (CFS)

CFS was more complex and interesting to implement. The core idea is tracking each process's **"virtual runtime"** - essentially how much CPU time it has consumed, weighted by its priority.

**Key Components:**
- **Nice-to-Weight Conversion**: I implemented `nice_to_weight()` using the standard Linux approximation where nice 0 = weight 1024, and each nice level changes weight by about 25%
- **Virtual Runtime Tracking**: Each process has a `vruntime` field that gets updated after execution using the formula: `vruntime += runtime * NICE_0_WEIGHT / process_weight`
- **Fair Selection**: The scheduler always picks the runnable process with the smallest vruntime
- **Dynamic Time Slices**: Time slices are calculated as `TARGET_LATENCY / runnable_processes` with a minimum granularity

The CFS implementation showed much better fairness compared to FCFS. Processes with different priorities got proportionally appropriate CPU shares, and the system remained responsive even under load.

### Multi-Level Feedback Queue (MLFQ) - Bonus

MLFQ was the most sophisticated scheduler I implemented. It uses **4 priority queues (0-3)** with different time slices:
- **Queue 0**: 1 tick (highest priority)
- **Queue 1**: 4 ticks  
- **Queue 2**: 8 ticks
- **Queue 3**: 16 ticks (lowest priority)

**Key Behaviors:**
- **New Process Placement**: All new processes start in queue 0
- **Priority-Based Selection**: Always schedule from the highest non-empty queue
- **Demotion Logic**: Processes that use their full time slice get demoted to the next lower queue
- **Voluntary Yield Handling**: Processes that yield before their time slice expires stay in the same queue
- **Starvation Prevention**: Every 48 ticks, all processes get boosted to queue 0

The implementation required several helper functions: `get_mlfq_time_slice()` for queue-specific time slices, `find_highest_priority_process()` for selection, `demote_process()` for queue management, and `boost_all_processes()` for aging.

---

## Testing and Results

I created `schedulertest.c` to generate CPU-intensive workloads for scheduler evaluation. The test spawns multiple processes that perform heavy computation, allowing me to observe scheduling behavior.

### Observed Behaviors:

**FCFS Results:**
```
FCFS: Scheduling PID 1 (ctime=0)
FCFS: Scheduling PID 2 (ctime=1)
```
Processes ran strictly in creation order, with clear sequential execution patterns.

**CFS Results:**
```
[CFS] PID: 1 | vRuntime: 0 | TimeSlice: 48
[CFS] PID: 2 | vRuntime: 1 | TimeSlice: 48
```
The scheduler showed fair time distribution with vruntime values increasing appropriately after execution.

**MLFQ Results:**
```
MLFQ: Scheduling PID 4 from queue 0 (time slice: 1)
MLFQ: Demoting PID 4 from queue 0 to queue 1
MLFQ: Priority boost - moving all processes to queue 0
```
Clear evidence of queue management, demotions, and periodic priority boosts working as designed.

---

## Performance Analysis and Observations

### Scheduler Comparison:

**Responsiveness**: MLFQ > CFS > FCFS. MLFQ's short time slices in high-priority queues made it most responsive to new processes. CFS provided good responsiveness through fair sharing. FCFS was poor for interactive workloads.

**Fairness**: CFS > MLFQ > FCFS. CFS guaranteed proportional fairness based on nice values. MLFQ provided good fairness for similar workloads but could favor I/O-bound processes. FCFS offered no fairness guarantees.

**Throughput**: FCFS > CFS > MLFQ for CPU-bound workloads. FCFS had minimal scheduling overhead. CFS added some overhead for vruntime calculations. MLFQ had the highest overhead due to queue management and frequent context switches.

**Starvation Prevention**: CFS and MLFQ both prevented starvation through their fairness mechanisms, while FCFS could starve later processes indefinitely.

---

## Implementation Challenges and Lessons Learned

### Technical Challenges:

1. **Lock Management**: Getting the process locking right was tricky, especially in the scheduler code where I needed to carefully acquire and release locks while avoiding deadlocks.

2. **Conditional Compilation**: Using `#ifdef` directives for different schedulers required careful organization to avoid compilation errors and ensure clean separation.

3. **Timer Precision**: The `ticks` counter granularity limited scheduler precision. Some processes showed 0 runtime in logs because they executed between timer interrupts.

4. **Debug Output**: Getting useful debug information without overwhelming the console required careful balance in the logging statements.

### Key Insights:

- **Scheduler Design Trade-offs**: There's no perfect scheduler - each design involves trade-offs between responsiveness, fairness, and throughput
- **Implementation Complexity**: More sophisticated schedulers require significantly more code and have higher overhead
- **Testing Importance**: Good test programs are crucial for validating scheduler behavior and understanding performance characteristics
- **Real-world Relevance**: This exercise helped me understand why modern operating systems use hybrid approaches and multiple scheduling classes

---

## Conclusion

This assignment provided valuable hands-on experience with core operating system concepts. Implementing the system call taught me about kernel interfaces and how user space communicates with the kernel. The scheduler implementations demonstrated the complexity and trade-offs involved in process management.

The project reinforced that **operating system design involves careful balance between competing goals** - fairness vs. performance, simplicity vs. sophistication, overhead vs. functionality. Each scheduler I implemented excelled in some areas while having limitations in others, which reflects the real-world challenges faced by OS designers.

Working directly with XV6 kernel code was initially intimidating but ultimately rewarding. It gave me confidence that I can understand and modify complex system software, which will be valuable for future systems programming work.