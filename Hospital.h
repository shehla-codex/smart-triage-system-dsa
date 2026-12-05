#pragma once
// ============================================================
//  Hospital.h  -  LEVEL 3: the whole system in one object
//
//  One hash table for ALL patients (fast search by CNIC) and
//  separate Heap + Queue + Doctor roster for EACH department.
// ============================================================
#include <string>
#include "Patient.h"
#include "MinHeap.h"
#include "Queue.h"
#include "HashTable.h"
#include "SymptomTable.h"
#include "DoctorRoster.h"

// Priority 1..URGENT_MAX go to a department's Heap, the rest to its OPD queue.
const int URGENT_MAX = 3;
// Aging: a waiting patient becomes 1 level more critical after this many
// patients have been served (a logical clock). In a real hospital this
// would be minutes; the logic is exactly the same.
const long AGING_INTERVAL = 3;

static const char* const DOCTOR_NAMES[DEPT_COUNT][2] = {
    {"Dr. Hamza", "Dr. Sana"},      // Emergency
    {"Dr. Bilal", "Dr. Ayesha"},    // Cardiology
    {"Dr. Usman", "Dr. Hira"}       // General
};

struct Department {
    std::string name;
    PriorityHeap heap;        // Task 1
    OPDQueue queue;           // Task 3
    DoctorRoster doctors;     // circular queue of doctors
};

struct Hospital {
    PatientHashTable table;      // Task 2 (all patients)
    SymptomTable symptoms;       // Level 2 scoring engine
    Department depts[DEPT_COUNT];
    long arrivalCounter;
    long clockTicks;             // logical clock for aging

    Hospital() : arrivalCounter(0), clockTicks(0) {
        for (int i = 0; i < SYMPTOM_SEED_COUNT; i++)
            symptoms.insert(SYMPTOM_SEEDS[i].name, SYMPTOM_SEEDS[i].weight, SYMPTOM_SEEDS[i].dept);
        for (int d = 0; d < DEPT_COUNT; d++) {
            depts[d].name = DEPT_NAMES[d];
            for (int k = 0; k < 2; k++) depts[d].doctors.add(DOCTOR_NAMES[d][k]);
        }
    }
};

// Put a patient into the right structure of his department.
inline void addToWaiting(Hospital& h, Patient* p) {
    Department& d = h.depts[p->dept];
    if (p->priority <= URGENT_MAX) d.heap.insert(p);     // O(log n)
    else d.queue.enqueue(p);                             // O(1)
}

// Take a waiting patient out of his department (heap: O(log n) via heapIndex).
inline void removeFromWaiting(Hospital& h, Patient* p) {
    Department& d = h.depts[p->dept];
    if (p->heapIndex != -1) d.heap.removeAt(p->heapIndex);
    else d.queue.remove(p);
}

// Aging for every department, called after each served patient.
inline void runAging(Hospital& h) {
    for (int d = 0; d < DEPT_COUNT; d++) {
        h.depts[d].heap.ageAll(h.clockTicks, AGING_INTERVAL);
        h.depts[d].queue.ageAndPromote(h.clockTicks, AGING_INTERVAL, URGENT_MAX, h.depts[d].heap);
    }
}
