#pragma once
// ============================================================
//  Patient.h  -  the patient record (the "Value" stored in the
//  Hash Table).
//  LEVEL 2: score, heapIndex, lastAgedAt
//  LEVEL 3: dept (department the patient is waiting in)
// ============================================================
#include <iostream>
#include <string>
#include "Stack.h"

// Departments (Level 3)
const int DEPT_COUNT = 3;
const int DEPT_EMERGENCY = 0;
const int DEPT_CARDIOLOGY = 1;
const int DEPT_GENERAL = 2;
static const char* const DEPT_NAMES[DEPT_COUNT] = {"Emergency", "Cardiology", "General"};

struct Patient {
    std::string cnic;       // unique key
    std::string name;
    int age;

    // current visit info
    std::string condition;  // symptoms entered at check-in
    int score;              // symptom score
    int priority;           // 1 (Critical) ... 5 (Normal)
    long arrivalNo;         // global arrival counter (tie-break)
    bool waiting;           // true if currently in a heap or queue
    int dept;               // which department's list the patient is in

    int heapIndex;          // position inside the heap, -1 = not in heap (Indexed Heap)
    long lastAgedAt;        // clock value when priority was last set / aged (Aging)

    VisitStack history;     // Task 4: previous visits

    Patient(const std::string& id, const std::string& n, int a)
        : cnic(id), name(n), age(a), condition(""), score(0), priority(5),
          arrivalNo(0), waiting(false), dept(DEPT_GENERAL),
          heapIndex(-1), lastAgedAt(0) {}
};

inline void printPatientLine(const Patient* p) {
    std::cout << "   #" << p->arrivalNo
              << "  " << p->name << " (CNIC: " << p->cnic << ", Age: " << p->age << ")"
              << "  Priority " << p->priority
              << "  [" << p->condition << "]\n";
}
