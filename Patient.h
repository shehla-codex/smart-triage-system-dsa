#pragma once
// ============================================================
//  Patient.h  -  the patient record (the "Value" stored in the
//  Hash Table).
//  LEVEL 2 additions: score, heapIndex, lastAgedAt
// ============================================================
#include <iostream>
#include <string>
#include "Stack.h"

struct Patient {
    std::string cnic;       // unique key
    std::string name;
    int age;

    // current visit info
    std::string condition;  // symptoms entered at check-in
    int score;              // symptom score (Level 2)
    int priority;           // 1 (Critical) ... 5 (Normal)
    long arrivalNo;         // global arrival counter (tie-break)
    bool waiting;           // true if currently in heap or queue

    int heapIndex;          // position inside the heap, -1 = not in heap (Indexed Heap)
    long lastAgedAt;        // clock value when priority was last set / aged (Aging)

    VisitStack history;     // Task 4: previous visits

    Patient(const std::string& id, const std::string& n, int a)
        : cnic(id), name(n), age(a), condition(""), score(0), priority(5),
          arrivalNo(0), waiting(false), heapIndex(-1), lastAgedAt(0) {}
};

inline void printPatientLine(const Patient* p) {
    std::cout << "   #" << p->arrivalNo
              << "  " << p->name << " (CNIC: " << p->cnic << ", Age: " << p->age << ")"
              << "  Priority " << p->priority
              << "  [" << p->condition << "]\n";
}
