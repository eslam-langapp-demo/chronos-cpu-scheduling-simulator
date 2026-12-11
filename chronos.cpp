// Chronos - CPU Scheduling Simulator (C++17)
// Algorithms: FCFS, SJF, SRTF, Priority (non-preemptive / preemptive), Round Robin
// Build:  g++ -std=c++17 -O2 chronos.cpp -o chronos
#include <algorithm>
#include <deque>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
using namespace std;

enum Algo { FCFS, SJF, SRTF, PRIO, PRIO_P, RR };
const char* NAMES[] = {"FCFS", "SJF", "SRTF", "Priority", "Priority (preemptive)", "Round Robin"};

struct Proc {
    int id, arr, bur, pr;
    int rem = 0, st = -1, fin = 0;
    int wt() const { return fin - arr - bur; }
    int ta() const { return fin - arr; }
    int rt() const { return st - arr; }
};

struct Result {
    vector<int> tl;      // one entry per time unit: process index, or -1 for idle
    vector<Proc> ps;
    double wt = 0, ta = 0, rt = 0, util = 0, thr = 0;
    int cs = 0;          // context switches
};

Result simulate(const vector<Proc>& in, Algo alg, int q) {
    Result r;
    r.ps = in;
    int n = r.ps.size();
    for (auto& p : r.ps) { p.rem = p.bur; p.st = -1; p.fin = 0; }

    auto key = [&](const Proc& p) {
        switch (alg) {
            case SJF:    return p.bur;
            case SRTF:   return p.rem;
            case PRIO:
            case PRIO_P: return p.pr;
            default:     return p.arr;   // FCFS
        }
    };
    bool preemptive = (alg == SRTF || alg == PRIO_P);

    int t = 0, done = 0, cur = -1, qc = 0;
    deque<int> rq;

    while (done < n && t < 100000) {
        if (alg == RR) {
            for (int i = 0; i < n; i++) if (r.ps[i].arr == t) rq.push_back(i);
            if (cur != -1 && qc >= q) { rq.push_back(cur); cur = -1; }   // quantum expired
            if (cur == -1 && !rq.empty()) { cur = rq.front(); rq.pop_front(); qc = 0; }
        } else if (cur == -1 || preemptive) {
            int best = -1;
            for (int i = 0; i < n; i++) {
                const Proc& p = r.ps[i];
                if (p.arr > t || p.rem == 0) continue;
                if (best == -1) { best = i; continue; }
                const Proc& b = r.ps[best];
                if (key(p) < key(b) || (key(p) == key(b) && p.arr < b.arr)) best = i;
            }
            // keep the running process on ties (avoids needless context switches)
            if (best != -1 && cur != -1 && key(r.ps[cur]) <= key(r.ps[best])) best = cur;
            if (best != -1) cur = best;
        }

        if (cur == -1) { r.tl.push_back(-1); t++; continue; }   // CPU idle

        Proc& p = r.ps[cur];
        if (p.st < 0) p.st = t;
        r.tl.push_back(cur);
        p.rem--; qc++; t++;
        if (p.rem == 0) { p.fin = t; done++; cur = -1; }
        else if (preemptive) cur = -1;   // re-evaluate next tick
    }

    int busy = 0, last = -2;
    for (int x : r.tl) {
        if (x >= 0) { busy++; if (last >= 0 && last != x) r.cs++; last = x; }
    }
    for (auto& p : r.ps) { r.wt += p.wt(); r.ta += p.ta(); r.rt += p.rt(); }
    r.wt /= n; r.ta /= n; r.rt /= n;
    r.util = r.tl.empty() ? 0 : 100.0 * busy / r.tl.size();
    r.thr = r.tl.empty() ? 0 : (double)n / r.tl.size();
    return r;
}

void printGantt(const Result& r) {
    struct Seg { int id, start, len; };
    vector<Seg> segs;
    for (int i = 0; i < (int)r.tl.size(); i++) {
        if (!segs.empty() && segs.back().id == r.tl[i]) segs.back().len++;
        else segs.push_back({r.tl[i], i, 1});
    }
    // wrap into rows of ~60 characters so it fits any terminal
    size_t i = 0;
    while (i < segs.size()) {
        string bar = "|", ruler;
        int width = 0;
        size_t j = i;
        for (; j < segs.size() && width < 60; j++) {
            int w = segs[j].len * 3;
            string name = segs[j].id < 0 ? "Idle" : "P" + to_string(r.ps[segs[j].id].id);
            int pad = max(0, w - 1 - (int)name.size());
            bar += string(pad / 2, ' ') + name + string(pad - pad / 2, ' ') + "|";
            string num = to_string(segs[j].start);
            ruler += num + string(max(0, w - (int)num.size()), ' ');
            width += w;
        }
        ruler += to_string(segs[j - 1].start + segs[j - 1].len);
        cout << "  " << bar << "\n  " << ruler << "\n\n";
        i = j;
    }
}

void printResult(const Result& r, Algo alg, int q) {
    cout << "\n=== " << NAMES[alg];
    if (alg == RR) cout << " (q = " << q << ")";
    cout << " ===\n\nGantt chart:\n";
    printGantt(r);

    cout << left << setw(9) << "Process" << setw(9) << "Arrival" << setw(7) << "Burst"
         << setw(7) << "Start" << setw(8) << "Finish" << setw(9) << "Waiting"
         << setw(12) << "Turnaround" << "Response\n";
    for (const auto& p : r.ps)
        cout << left << setw(9) << ("P" + to_string(p.id)) << setw(9) << p.arr << setw(7) << p.bur
             << setw(7) << p.st << setw(8) << p.fin << setw(9) << p.wt()
             << setw(12) << p.ta() << p.rt() << "\n";

    cout << fixed << setprecision(2)
         << "\nAverage waiting time    : " << r.wt
         << "\nAverage turnaround time : " << r.ta
         << "\nAverage response time   : " << r.rt
         << "\nCPU utilization         : " << r.util << " %"
         << "\nThroughput              : " << r.thr << " processes/unit"
         << "\nContext switches        : " << r.cs << "\n";
}

void compareAll(const vector<Proc>& procs, int q) {
    cout << "\n=== Comparison of all algorithms ===\n\n"
         << left << setw(24) << "Algorithm" << setw(12) << "Avg WT" << setw(12) << "Avg TAT"
         << setw(12) << "Avg RT" << "Ctx switches\n";
    double bestWt = 1e18;
    string bestName;
    cout << fixed << setprecision(2);
    for (int a = FCFS; a <= RR; a++) {
        Result r = simulate(procs, (Algo)a, q);
        cout << left << setw(24) << NAMES[a] << setw(12) << r.wt << setw(12) << r.ta
             << setw(12) << r.rt << r.cs << "\n";
        if (r.wt < bestWt) { bestWt = r.wt; bestName = NAMES[a]; }
    }
    cout << "\nLowest average waiting time: " << bestName << " (" << bestWt << ")\n";
}

vector<Proc> readProcesses() {
    int n;
    cout << "Number of processes (0 = load example): ";
    cin >> n;
    vector<Proc> v;
    if (n <= 0) {
        int ex[5][3] = {{0, 8, 3}, {1, 4, 1}, {2, 9, 4}, {3, 5, 2}, {6, 2, 5}};
        for (int i = 0; i < 5; i++) v.push_back({i + 1, ex[i][0], ex[i][1], ex[i][2]});
        return v;
    }
    for (int i = 1; i <= n; i++) {
        Proc p; p.id = i;
        cout << "P" << i << "  arrival burst priority: ";
        cin >> p.arr >> p.bur >> p.pr;
        if (p.bur < 1) p.bur = 1;
        v.push_back(p);
    }
    return v;
}

int main() {
    cout << "Chronos - CPU Scheduling Simulator\n"
         << "(priority: lower number = higher priority)\n\n";
    vector<Proc> procs = readProcesses();
    int q = 3;

    while (true) {
        cout << "\n1) FCFS   2) SJF   3) SRTF   4) Priority   5) Priority (preemptive)\n"
             << "6) Round Robin   7) Compare all   8) New processes   0) Exit\n> ";
        int c;
        if (!(cin >> c) || c == 0) break;
        if (c >= 1 && c <= 6) {
            if (c == 6) { cout << "Time quantum: "; cin >> q; if (q < 1) q = 1; }
            Algo a = (Algo)(c - 1);
            printResult(simulate(procs, a, q), a, q);
        } else if (c == 7) {
            compareAll(procs, q);
        } else if (c == 8) {
            procs = readProcesses();
        }
    }
    return 0;
}
