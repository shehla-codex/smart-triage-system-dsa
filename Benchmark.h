#pragma once
// ============================================================
//  Benchmark.h  -  LEVEL 2: Benchmark Mode
//  Generates N random patients in SEPARATE structures (your real
//  hospital data is not touched), measures every operation with
//  std::chrono and checks correctness. This PROVES the
//  "search within 1 second" requirement with real numbers.
// ============================================================
#include <iostream>
#include <iomanip>
#include <string>
#include <chrono>
#include <random>
#include "Patient.h"
#include "MinHeap.h"
#include "HashTable.h"
#include "Queue.h"

namespace bench {

typedef std::chrono::steady_clock Clock;

inline double elapsedUs(Clock::time_point a, Clock::time_point b) {
    return std::chrono::duration<double, std::micro>(b - a).count();
}

inline void printRow(const std::string& name, int ops, double totalUs, const std::string& bigO) {
    double avg = ops > 0 ? totalUs / ops : 0.0;
    std::cout << "   " << std::left << std::setw(30) << name
              << std::right << std::setw(8) << ops
              << std::setw(14) << std::fixed << std::setprecision(2) << totalUs / 1000.0
              << std::setw(13) << std::setprecision(3) << avg
              << "   " << bigO << "\n";
}

} // namespace bench

inline void runBenchmark(int n) {
    using namespace bench;
    const int URGENT_LIMIT = 3;
    std::mt19937_64 rng(2026);

    std::cout << "\nGenerating " << n << " random patients...\n";

    PatientHashTable table(11);
    table.setAnnounceRehash(false);      // we print the count at the end instead
    PriorityHeap heap;
    OPDQueue queue;

    // ---- create patients (not timed). CNICs are unique by construction ----
    Patient** all = new Patient*[n];
    for (int i = 0; i < n; i++) {
        unsigned long long id = 3520000000000ULL + (unsigned long long)i * 7919ULL + rng() % 7919ULL;
        all[i] = new Patient(std::to_string(id), "Patient" + std::to_string(i), (int)(rng() % 90));
        all[i]->priority = 1 + (int)(rng() % 5);
        all[i]->arrivalNo = i + 1;
        all[i]->waiting = true;
    }

    int urgentCount = 0, normalCount = 0;
    for (int i = 0; i < n; i++) {
        if (all[i]->priority <= URGENT_LIMIT) urgentCount++; else normalCount++;
    }

    std::cout << std::endl;
    std::cout << "   " << std::left << std::setw(30) << "Operation"
              << std::right << std::setw(8) << "Ops"
              << std::setw(14) << "Total (ms)"
              << std::setw(13) << "Avg (us)" << "   Theory\n"
              << "   " << std::string(78, '-') << "\n";

    // ---- A) Hash insert ----
    Clock::time_point t0 = Clock::now();
    for (int i = 0; i < n; i++) table.insert(all[i]);
    Clock::time_point t1 = Clock::now();
    printRow("Hash insert (with rehash)", n, elapsedUs(t0, t1), "O(1) amortized");

    // ---- B) Heap insert / Queue enqueue ----
    Patient** inHeap = new Patient*[urgentCount > 0 ? urgentCount : 1];
    int h = 0;
    t0 = Clock::now();
    for (int i = 0; i < n; i++)
        if (all[i]->priority <= URGENT_LIMIT) heap.insert(all[i]);
    t1 = Clock::now();
    for (int i = 0; i < n; i++)
        if (all[i]->priority <= URGENT_LIMIT) inHeap[h++] = all[i];
    printRow("Heap insert", urgentCount, elapsedUs(t0, t1), "O(log n)");

    t0 = Clock::now();
    for (int i = 0; i < n; i++)
        if (all[i]->priority > URGENT_LIMIT) queue.enqueue(all[i]);
    t1 = Clock::now();
    printRow("Queue enqueue", normalCount, elapsedUs(t0, t1), "O(1)");

    // ---- C) Hash search (random patients, each timed to find the worst case) ----
    int* order = new int[n];
    for (int i = 0; i < n; i++) order[i] = (int)(rng() % n);
    double totalSearch = 0, maxSearch = 0;
    int found = 0;
    for (int i = 0; i < n; i++) {
        const std::string& key = all[order[i]]->cnic;
        Clock::time_point a = Clock::now();
        Patient* p = table.search(key);
        Clock::time_point b = Clock::now();
        double us = elapsedUs(a, b);
        totalSearch += us;
        if (us > maxSearch) maxSearch = us;
        if (p != nullptr) found++;
    }
    printRow("Hash search by CNIC", n, totalSearch, "O(1) average");

    // ---- D) Linear search for comparison (what happens WITHOUT a hash table) ----
    int m = n < 200 ? n : 200;
    int linearFound = 0;
    t0 = Clock::now();
    for (int i = 0; i < m; i++) {
        const std::string& key = all[order[i]]->cnic;
        for (int j = 0; j < n; j++) {
            if (all[j]->cnic == key) { linearFound++; break; }
        }
    }
    t1 = Clock::now();
    double linearTotal = elapsedUs(t0, t1);
    printRow("Linear search (no hash)", m, linearTotal, "O(n)");

    // ---- E) Indexed-heap priority update ----
    int k = n / 10 < urgentCount ? n / 10 : urgentCount;
    if (k < 1 && urgentCount > 0) k = 1;
    int* sel = new int[k > 0 ? k : 1];
    int* newPr = new int[k > 0 ? k : 1];
    for (int i = 0; i < k; i++) {
        sel[i] = (int)(rng() % urgentCount);
        newPr[i] = 1 + (int)(rng() % URGENT_LIMIT);
    }
    t0 = Clock::now();
    for (int i = 0; i < k; i++) {
        Patient* p = inHeap[sel[i]];
        p->priority = newPr[i];
        heap.updatePriority(p);
    }
    t1 = Clock::now();
    printRow("Heap priority update (index)", k, elapsedUs(t0, t1), "O(log n)");

    // ---- F) Heap extract (all) + order check ----
    int heapSize = heap.getSize();
    Patient** out = new Patient*[heapSize > 0 ? heapSize : 1];
    t0 = Clock::now();
    for (int i = 0; i < heapSize; i++) out[i] = heap.extractMin();
    t1 = Clock::now();
    printRow("Heap extract-min", heapSize, elapsedUs(t0, t1), "O(log n)");
    bool heapOrderOk = true;
    for (int i = 1; i < heapSize; i++) {
        Patient* a = out[i - 1];
        Patient* b = out[i];
        bool ok = a->priority < b->priority ||
                  (a->priority == b->priority && a->arrivalNo < b->arrivalNo);
        if (!ok) { heapOrderOk = false; break; }
    }

    // ---- G) Queue dequeue (all) + FIFO check ----
    int qSize = queue.size();
    Patient** qout = new Patient*[qSize > 0 ? qSize : 1];
    t0 = Clock::now();
    for (int i = 0; i < qSize; i++) qout[i] = queue.dequeue();
    t1 = Clock::now();
    printRow("Queue dequeue", qSize, elapsedUs(t0, t1), "O(1)");
    bool fifoOk = true;
    for (int i = 1; i < qSize; i++)
        if (qout[i - 1]->arrivalNo >= qout[i]->arrivalNo) { fifoOk = false; break; }

    // ---- Results ----
    std::cout << "\n   CORRECTNESS CHECKS\n"
              << "   Hash search found all patients : " << (found == n ? "PASS" : "FAIL")
              << " (" << found << "/" << n << ")\n"
              << "   Linear search found all targets: " << (linearFound == m ? "PASS" : "FAIL")
              << " (" << linearFound << "/" << m << ")\n"
              << "   Heap served in priority order  : " << (heapOrderOk ? "PASS" : "FAIL") << "\n"
              << "   Queue served in FIFO order     : " << (fifoOk ? "PASS" : "FAIL") << "\n";

    std::cout << "\n   REQUIREMENT: search a patient within 1 second\n"
              << "   Slowest single hash search     : " << std::fixed << std::setprecision(3)
              << maxSearch << " us  (limit = 1,000,000 us)  -> "
              << (maxSearch < 1000000.0 ? "PASS" : "FAIL") << "\n";

    double hashAvg = totalSearch / n;
    double linAvg = m > 0 ? linearTotal / m : 0.0;
    if (hashAvg > 0 && linAvg > hashAvg)
        std::cout << "   Hash search is about " << std::setprecision(0) << (linAvg / hashAvg)
                  << "x faster than linear search at n = " << n << "\n";
    else
        std::cout << "   (n is too small to see a clear difference, try a bigger n)\n";

    std::cout << "\n   HASH TABLE STATS\n";
    table.printStats();

    delete[] all;       // only the pointer array; the hash table owns the patients
    delete[] inHeap;
    delete[] order;
    delete[] sel;
    delete[] newPr;
    delete[] out;
    delete[] qout;
}
