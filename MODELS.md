# Integrated model reference

## What is being demonstrated

Models 1–24 are teaching models. They run as ordinary user-space C++ programs. They do not change the OpenIndiana scheduler, memory manager, storage devices or synchronization state. The examples make scheduling rules visible and comparable using the same jobs. Exact kernel and hardware behavior can differ. Models 25–27 execute real operations on the system that runs the application, using the calling account.

Use space-separated nonnegative integers. Each token has at most six digits and a workload at most 64 tokens. Invalid workloads show an explanation. Times, page numbers, tracks and buffer sizes in the models are classroom units. Defaults and instructions live in src/simulation/lessons.cpp.

## CPU scheduling · src/simulation/cpu.cpp

Models 1–5 use a single CPU, zero switching cost, and one CPU burst per job. Enter a quantum followed by arrival, burst and priority for each job. The quantum matters for 3 and 5. Input order assigns IDs P1 onward. Up to ten jobs and 500 total ticks are supported. The ready list shows queued jobs after each dispatch. Ties favor earlier arrivals, then input order.

| Number | Policy | Observe |
|---|---|---|
| 1 | First come, first served | A long first job delays short jobs |
| 2 | Non-preemptive shortest job first | Only arrived jobs participate |
| 3 | Round robin | New arrivals join before the expired job returns to the queue |
| 4 | Non-preemptive priority | Smaller values have higher priority |
| 5 | Multilevel queue | Priority zero jobs use foreground round robin. Background FCFS is preempted on foreground arrival. A preempted job resumes before other background jobs. |

Turnaround = finish − arrival. Waiting = turnaround − burst. Response = first run − arrival. In lesson 5 try `3 0 6 2 2 1 0` to see the foreground job interrupt the background job.

## Memory · src/simulation/memory.cpp

| Number | Policy | How to explain the trace |
|---|---|---|
| 6 | FIFO | Replace the oldest loaded page even if recently used |
| 7 | LRU | Replace the page with the oldest access |
| 8 | Optimal | Evict the page whose next use is furthest away. Future references are known only in this model. |
| 9 | Paging | Divide a logical address by the page size. The quotient selects a page, the remainder is the offset. Physical address = frame × page size + offset. An absent page faults. |
| 10 | Segmentation | Select a segment by ID, check offset against its exclusive limit, then add its base. |
| 11–13 | First, best and worst fit | Allocate within a contiguous hole. Compare the first sufficient hole, smallest sufficient hole and largest sufficient hole. Requests split holes and never free them. |

Replacement takes a frame count of 1–10 followed by references. A dash means unused. Paging takes a page size and logical addresses. Its page table is [5, 2, absent, 7]. Segmentation takes segment/offset pairs and uses (base, length) values (1000,500), (4000,100), (9000,256). Allocation takes five hole sizes followed by requests in KiB. A failed request with enough total free memory demonstrates external fragmentation.

## Disk scheduling · src/simulation/disk.cpp

Models 14–19 use a movable head on tracks 0 through 199. Enter the initial track followed by the request queue. Distance is the sum of absolute changes. This is a mechanical disk model, not a benchmark of a virtual disk, ZFS or an SSD.

| Number | Algorithm | Rule |
|---|---|---|
| 14 | FCFS | Preserve request order |
| 15 | SSTF | Choose nearest request, breaking ties by input order |
| 16 | SCAN | Sweep upward to 199 before reversing for remaining lower requests |
| 17 | C-SCAN | Sweep to 199 and wrap to 0 before serving remaining lower requests |
| 18 | LOOK | Reverse at the last request in the sweep |
| 19 | C-LOOK | Wrap from the highest request to the lowest remaining request |

Movement stops at the final service. Wrap distance is included. No real storage is modified.

## Deadlock and synchronization · src/simulation/coordination.cpp

20. **Detection and recovery.** Each of three processes holds a different single-instance resource. Inputs list the owners each process is waiting for. Zero means runnable. Follow the edges. A repeated vertex indicates a cycle. The trace identifies a process whose removal would break that cycle.
21. **Banker's avoidance.** Enter the process index 0–4 and a request for A, B and C. The trace prints the initial allocations, maximum claims and available resources. It checks outstanding need and availability, tentatively grants the request, and looks for an order in which all processes can finish. An unsafe state lacks a guaranteed completion order under the maximum claims. This is distinct from a detected deadlock.
22. **Producer and consumer.** Enter capacity 1–12, then 1 for a producer or 0 for a consumer. The empty and full permit counts always sum to capacity after each operation. Requests that cannot proceed are retried once a permit becomes available.
23. **Readers and writers.** Enter 1 for a new reader, 2 for a writer or 0 to release the oldest active user. Concurrent readers are allowed. A writer is exclusive. A waiting writer blocks subsequent readers from overtaking it.
24. **Dining philosophers and prevention.** Choose 2–10 philosophers. First, everyone takes the left fork. Then replay with lower-numbered fork first. Resource ordering prevents circular wait. No real thread is left blocked.

## Real synchronization and IPC · src/simulation/native.cpp

25. Two real C++ threads wait on a POSIX semaphore. The parent posts two permits. A mutex protects each increment. Compare the final counter with twice the input. The worker completion order can vary. Neither an unsynchronized data race nor a deliberate real deadlock is required.
26. A parent creates an anonymous shared mapping with mmap and forks. Its child increments the integer. The parent waits with waitpid before reading and unmaps the region on completion. A default input of 41 should produce 42.
27. A parent creates a private, owner-only System V message queue. Its child sends the input value. The parent reaps the child, receives a type-1 message, verifies the payload and removes the queue. Send and receive are nonblocking. A forced termination can interrupt cleanup. Use the normal exit controls.

The live models run only local code and do not change existing services, processes or files. They depend on permissions and IPC resource limits in the guest or zone. If a call fails, record the error. The application does not substitute a simulated success.

## Relation to the original project

Compare CPU and process views with models 1–5, physical and virtual memory statistics with models 6–13, and ZFS and disk inventory with models 14–19. The existing application uses asynchronous refreshes, process controls and reporting. The embedded models make waiting, coordination and IPC explicit. Treat the original observations and the controlled workloads as different kinds of evidence.
