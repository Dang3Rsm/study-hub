# Operating systems

```bash
cd experiments && make run        # 8 C experiments (Linux, gcc, pthreads)
python3 simulators.py             # scheduling / page replacement / Banker's / disk scheduling, with textbook-verified tests
```

| Experiment | What you observe | Interview concept |
|---|---|---|
| 01_process_lifecycle | fork/exec/wait, COW copy of variables, zombie in `ps`, fork-count puzzle | process vs program, PCB, process states, zombie/orphan |
| 02_race_mutex_atomic | lost updates without sync; mutex vs atomic cost | race condition, critical section, atomicity |
| 03_producer_consumer_semaphores | bounded buffer with counting semaphores | semaphores, ordering of wait() calls |
| 04_deadlock_and_fixes | real deadlock (escaped via timeout), lock ordering, trylock | Coffman conditions, prevention/avoidance/detection |
| 05_dining_philosophers | resource hierarchy solution | classic sync problems, starvation |
| 06_reader_writer | rwlock vs mutex throughput | readers-writers, writer starvation |
| 07_virtual_memory | lazy allocation, minor fault cost, copy-on-write after fork | paging, page faults, demand paging, COW, TLB |
| 08_ipc_pipe_shm | pipe vs shared-memory throughput, signals | IPC mechanisms |

`simulators.py` is for numerical questions in OAs and interviews: FCFS/SJF/SRTF/priority/RR averages, FIFO/LRU/OPT/Clock faults,
Belady's anomaly, Banker's safe sequence, FCFS/SSTF/SCAN/C-SCAN/LOOK/C-LOOK head movement. **Solve on paper first**, then check.
(C-SCAN totals here include the return sweep from the last cylinder to 0; some textbooks exclude it, so state your convention.)

Theory: [`../wiki/os.html`](../wiki/os.html). Q&A: [`../interview/cs_fundamentals_questions.html`](../interview/cs_fundamentals_questions.html).
