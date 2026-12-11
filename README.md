# Chronos - CPU Scheduling Simulator

Chronos simulates classic CPU scheduling algorithms on a set of processes and shows a Gantt chart together with the usual performance numbers: waiting time, turnaround time, response time, CPU utilization, throughput and context switches.

## Algorithms

- FCFS (First Come First Served)
- SJF (Shortest Job First, non-preemptive)
- SRTF (Shortest Remaining Time First, preemptive SJF)
- Priority scheduling, non-preemptive
- Priority scheduling, preemptive
- Round Robin with a configurable time quantum
- Compare all algorithms on the same process set

## Files

| File | What it is |
| --- | --- |
| `chronos.cpp` | Console version, C++17, single file |
| `index.html` | Browser version, single file with inline CSS and JavaScript |

## Build and run the C++ version

```bash
g++ -std=c++17 -O2 chronos.cpp -o chronos
./chronos
```

The program reads processes (arrival time, burst time, priority) from the console and offers a menu to run any algorithm, compare all of them, or enter a new process set. Round Robin asks for the time quantum.

## Run the browser version

Open `index.html` in any modern browser. No build step and no server needed: everything is inline. It has a light/dark theme, an editable process table, a Gantt chart and the same statistics as the console version.
