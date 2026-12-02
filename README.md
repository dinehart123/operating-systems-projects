# Operating Systems Projects

Three systems-programming projects in C++ (C++11, POSIX threads), covering CPU scheduling, virtual memory and synchronization. Each project lives in its own folder with its own Makefile.

| Project | Topic | Key concepts |
|---|---|---|
| [`scheduling/`](scheduling) | CPU scheduling | FCFS and Round Robin dispatching, time quantum, multithreaded simulation |
| [`pagetabling-with-tlb/`](pagetabling-with-tlb) | Virtual memory | Multi-level page tables, TLB caching, virtual-to-physical address translation |
| [`mutual-exclusion-and-monitors/`](mutual-exclusion-and-monitors) | Synchronization | Producer–consumer pipeline, mutexes, condition variables, semaphores, bounded buffers |

## Projects

### CPU Scheduling — `scheduling/`
A robot charging-bay simulator that schedules robots competing for a limited number of charging slots. It reads each robot's workload from a file and dispatches them with either **First-Come-First-Served** or **Round Robin**.

```bash
cd scheduling && make
./chargebay test1_fcfs.txt -s fcfs
./chargebay test2_rr.txt -s rr -q 2      # -q sets the charge quantum
```

### Paging with a TLB — `pagetabling-with-tlb/`
A memory-management-unit simulator that translates 32-bit virtual addresses using a configurable **multi-level page table** and an LRU-evicting **translation lookaside buffer**, processing real memory-access traces and reporting hits, misses and page-table usage.

```bash
cd pagetabling-with-tlb && make
./gpummu -c 8 -o summary trace.tr 10 10   # 2-level table (10+10 bits), 8-entry TLB
./gpummu -n 20 -c 5 -o va2pa_tlb_ptwalk trace.tr 4 8 6
```
`-n` limits how many addresses are processed, `-c` sets TLB size, and `-o` picks the output mode (`summary`, `bitmasks`, `offset`, `vpn2ppn`, `va2pa`, `va2pa_tlb_ptwalk`).

### Mutual Exclusion & Monitors — `mutual-exclusion-and-monitors/`
A multithreaded car-assembly line modeled as a chain of **producer–consumer** stages: welding robots produce sedan and SUV bodies, paint robots (aquacoat and primer) paint them, and a final-line robot finishes each car. Shared bounded conveyors are protected with mutexes and condition variables, with a semaphore serializing log output.

```bash
cd mutual-exclusion-and-monitors && make
./carassembly -n 100 -s 10 -u 12 -a 12 -p 18 -f 15
```
`-n` total cars, and `-s`/`-u`/`-a`/`-p`/`-f` set the production time (ms) of the sedan, SUV, aquacoat, primer and finish stages.

## Building
Requires `g++` and `make` on Linux or macOS. Run `make` inside any project folder; `make clean` removes build output. Several Makefiles include `make test1`, `make test2`, … targets with sample runs.

---
Originally developed as coursework for CS 480 (Operating Systems). Each folder keeps its full original commit history.
