# Classroom walkthrough · one window

1. **Overview**. Identify the guest release, host, CPU, memory and filesystem. Use Refresh. Explain that live readings come from OS interfaces.
2. **CPU**. Open Simulate scheduling and select Round robin. Play the timeline. Change the quantum to 1 and click Simulate. Restore the default and click Show all. With the default input, mean waiting times are 5.50 ticks for FCFS, 4.00 for SJF and 5.00 for round robin. The current load above the timeline continues updating independently. Explain why simulated ticks are different from the live CPU percentage.
3. **Memory**. Expand Simulate memory and select FIFO. Click Show all. The comparison gives 10 FIFO faults, 9 LRU faults and 7 optimal faults. Select Paging to show that address 1027 maps to 2051. Address 2048 faults. In Allocation, first fit rejects 426 KiB despite enough total free space, while best fit accommodates it.
4. **Processes**. Inspect a real process and its ancestry. Open Coordination & IPC. For Detection compare the cycle 2 3 1 with 2 3 0. For Banker's algorithm compare 1 1 0 2 with 4 3 3 0. A request can be unsafe before a deadlock occurs. Show how ordered forks prevent a cycle in Dining philosophers.
5. **Processes, live demo**. Select Shared memory, enter 41 and click Run live. Show the child PID and the parent's result of 42. The demo creates its own child. In Message queue use 314 and check cleanup. Mutex and semaphore should produce 20000 from two workers at 10000 increments each.
6. **Storage**. Inspect filesystem usage. Expand Simulate disk I/O and compare FCFS at 640 tracks with SSTF at 236. These are textbook mechanical head movements. No disk is repositioned or written.
7. **Reports**. Click Report inside the expanded panel and save a PDF. Then generate a real system overview from the report category menu. Show how the labels distinguish the two sources.

Keep all service and software changes uncommitted during a presentation. If a guest privilege is missing, show the limitation and explain the affected OS interface.
