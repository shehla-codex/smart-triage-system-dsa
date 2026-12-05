#pragma once
// ============================================================
//  Patient.h  -  the patient record (this is the "Value"
//  stored inside the Hash Table).
// ============================================================
#include <iostream>
#include <string>
#include "Stack.h"

struct Patient {
    std::string cnic;       // unique key
    std::string name;
    int age;

    // current visit info
    std::string condition;
    int priority;           // 1 (Critical) ... 5 (Normal)
    long arrivalNo;         // global arrival counter (used for tie-break)
    bool waiting;           // true if currently in heap or queue

    VisitStack history;     // Task 4: previous visits

    Patient(const std::string& id, const std::string& n, int a)
        : cnic(id), name(n), age(a), condition(""), priority(5),
          arrivalNo(0), waiting(false) {}
};

inline void printPatientLine(const Patient* p) {
    std::cout << "   #" << p->arrivalNo
              << "  " << p->name << " (CNIC: " << p->cnic << ", Age: " << p->age << ")"
              << "  Priority " << p->priority
              << "  [" << p->condition << "]\n";
}
