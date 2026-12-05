// ============================================================
//  Smart Triage System - City Hospital Rawalpindi
//  LEVEL 1 (MUST): Heap + Hash Table + Queue + Stack
//  All data structures are written from scratch (no STL
//  containers like priority_queue / unordered_map / stack).
// ============================================================
#include <iostream>
#include <string>
#include <ctime>
#include "Patient.h"
#include "MinHeap.h"
#include "HashTable.h"
#include "Queue.h"
#include "Stack.h"

using namespace std;

// Priority 1..URGENT_MAX go to the Heap (emergency / urgent).
// Priority above that goes to the normal FIFO OPD queue.
const int URGENT_MAX = 3;

// ---------- Condition -> Priority table (automatic priority) ----------
struct Condition {
    const char* name;
    int priority;
};

const Condition CONDITIONS[] = {
    {"Cardiac arrest / Unconscious",       1},
    {"Severe bleeding / Major accident",   1},
    {"Chest pain / Breathing difficulty",  2},
    {"Seizure / Stroke symptoms",          2},
    {"Fracture / Deep wound",              3},
    {"Severe abdominal pain / Vomiting",   3},
    {"High fever",                         4},
    {"Minor injury / Sprain",              4},
    {"Cold, cough, flu",                   5},
    {"Routine checkup",                    5}
};
const int CONDITION_COUNT = sizeof(CONDITIONS) / sizeof(CONDITIONS[0]);

// ---------- Input helpers ----------
string readLine(const string& prompt) {
    string s;
    while (true) {
        cout << prompt;
        getline(cin, s);
        if (!s.empty()) return s;
        cout << "   Input cannot be empty.\n";
    }
}

int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        string s = readLine(prompt);
        try {
            size_t used = 0;
            int v = stoi(s, &used);
            if (used == s.length() && v >= lo && v <= hi) return v;
        } catch (...) {}
        cout << "   Enter a number between " << lo << " and " << hi << ".\n";
    }
}

string currentDateTime() {
    time_t t = time(nullptr);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", localtime(&t));
    return string(buf);
}

// ---------- Menu actions ----------

// FLOW: CNIC -> hash search -> (new or returning) -> condition ->
//       auto priority -> Heap (urgent) or Queue (normal)
void checkInPatient(PatientHashTable& table, PriorityHeap& heap,
                    OPDQueue& queue, long& arrivalCounter) {
    cout << "\n--- Patient Check-in ---\n";
    string cnic = readLine("Enter CNIC / ID: ");

    Patient* p = table.search(cnic);            // O(1) average
    if (p != nullptr) {
        if (p->waiting) {
            cout << "   " << p->name << " is already waiting in the system.\n";
            return;
        }
        cout << "   Returning patient: " << p->name
             << " (" << p->history.size() << " previous visit(s))\n";
    } else {
        string name = readLine("Enter name: ");
        int age = readInt("Enter age: ", 0, 120);
        p = new Patient(cnic, name, age);
        table.insert(p);
        cout << "   New patient record created.\n";
    }

    cout << "\nSelect condition:\n";
    for (int i = 0; i < CONDITION_COUNT; i++)
        cout << "   " << (i + 1) << ". " << CONDITIONS[i].name << "\n";
    int choice = readInt("Choice: ", 1, CONDITION_COUNT);

    p->condition = CONDITIONS[choice - 1].name;
    p->priority = CONDITIONS[choice - 1].priority;   // automatic priority
    p->arrivalNo = ++arrivalCounter;
    p->waiting = true;

    if (p->priority <= URGENT_MAX) {
        heap.insert(p);                              // O(log n)
        cout << "   -> Priority " << p->priority << ": added to URGENT heap.\n";
    } else {
        queue.enqueue(p);                            // O(1)
        cout << "   -> Priority " << p->priority << ": added to normal OPD queue.\n";
    }
}

// FLOW: heap first (most critical), else OPD queue.
//       After treatment, push the visit on the patient's stack.
void callNextPatient(PriorityHeap& heap, OPDQueue& queue) {
    cout << "\n--- Doctor: Call Next Patient ---\n";
    Patient* p = nullptr;
    string source;

    if (!heap.isEmpty()) {
        p = heap.extractMin();                       // O(log n)
        source = "URGENT";
    } else if (!queue.isEmpty()) {
        p = queue.dequeue();                         // O(1)
        source = "OPD";
    }

    if (p == nullptr) {
        cout << "   No patients are waiting.\n";
        return;
    }

    cout << "   Next patient (" << source << "):\n";
    printPatientLine(p);

    string diagnosis = readLine("Doctor's diagnosis / note: ");
    Visit v = { currentDateTime(), diagnosis, p->priority };
    p->history.push(v);                              // O(1)
    p->waiting = false;
    cout << "   Visit saved to patient history.\n";
}

void searchPatient(const PatientHashTable& table) {
    cout << "\n--- Search Patient ---\n";
    string cnic = readLine("Enter CNIC / ID: ");
    Patient* p = table.search(cnic);
    if (p == nullptr) {
        cout << "   Patient not found.\n";
        return;
    }
    cout << "   Name: " << p->name << " | Age: " << p->age
         << " | Total visits: " << p->history.size() << "\n";
    if (p->waiting) {
        cout << "   Status: WAITING (Priority " << p->priority
             << ", " << p->condition << ")\n";
    } else {
        cout << "   Status: not in waiting list\n";
    }
}

void viewHistory(const PatientHashTable& table) {
    cout << "\n--- Patient History (latest visit first) ---\n";
    string cnic = readLine("Enter CNIC / ID: ");
    Patient* p = table.search(cnic);
    if (p == nullptr) {
        cout << "   Patient not found.\n";
        return;
    }
    cout << "   Patient: " << p->name << "\n";
    p->history.displayAll();
}

void showWaiting(const PriorityHeap& heap, const OPDQueue& queue) {
    cout << "\n--- Waiting List ---\n";
    cout << "URGENT (" << heap.getSize() << ") - most critical first:\n";
    heap.displayInOrder();
    cout << "NORMAL OPD (" << queue.size() << ") - first come first served:\n";
    queue.display();
}

int main() {
    PatientHashTable table;
    PriorityHeap heap;
    OPDQueue queue;
    long arrivalCounter = 0;

    while (true) {
        cout << "\n=========== SMART TRIAGE SYSTEM ===========\n"
             << " 1. Patient check-in\n"
             << " 2. Doctor: call next patient\n"
             << " 3. Search patient by CNIC / ID\n"
             << " 4. View patient history\n"
             << " 5. Show waiting lists\n"
             << " 0. Exit\n";
        int choice = readInt("Choice: ", 0, 5);

        switch (choice) {
            case 1: checkInPatient(table, heap, queue, arrivalCounter); break;
            case 2: callNextPatient(heap, queue); break;
            case 3: searchPatient(table); break;
            case 4: viewHistory(table); break;
            case 5: showWaiting(heap, queue); break;
            case 0: cout << "Goodbye!\n"; return 0;
        }
    }
}
