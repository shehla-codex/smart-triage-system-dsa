// ============================================================
//  Smart Triage System - City Hospital Rawalpindi
//  LEVEL 1 (core)  : Heap + Hash Table + Queue + Stack
//  LEVEL 2 (add-on): Symptom Scoring, Indexed Heap, Aging,
//                    Rehashing + Stats, Benchmark Mode
//  All data structures are written from scratch (no STL
//  containers like priority_queue / unordered_map / stack).
// ============================================================
#include <iostream>
#include <string>
#include <ctime>
#include <cctype>
#include "Patient.h"
#include "MinHeap.h"
#include "HashTable.h"
#include "Queue.h"
#include "Stack.h"
#include "SymptomTable.h"
#include "Benchmark.h"

using namespace std;

// Priority 1..URGENT_MAX go to the Heap (urgent), the rest to the OPD queue.
const int URGENT_MAX = 3;
// Aging: a waiting patient becomes 1 level more critical after this many
// patients have been served by the doctor (a logical clock). In a real
// hospital this would be minutes; the logic is exactly the same.
const long AGING_INTERVAL = 3;
const int MAX_SYMPTOMS = 10;

// Everything the hospital needs, in one place.
struct Hospital {
    PatientHashTable table;      // Task 2
    PriorityHeap heap;           // Task 1
    OPDQueue queue;              // Task 3
    SymptomTable symptoms;       // Level 2: scoring engine
    long arrivalCounter;
    long clockTicks;             // Level 2: logical clock for aging

    Hospital() : arrivalCounter(0), clockTicks(0) {
        for (int i = 0; i < SYMPTOM_SEED_COUNT; i++)
            symptoms.insert(SYMPTOM_SEEDS[i].name, SYMPTOM_SEEDS[i].weight);
    }
};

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

string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t");
    return s.substr(a, b - a + 1);
}

string toLower(string s) {
    for (size_t i = 0; i < s.size(); i++) s[i] = (char)tolower((unsigned char)s[i]);
    return s;
}

string currentDateTime() {
    time_t t = time(nullptr);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", localtime(&t));
    return string(buf);
}

void printSymptomList() {
    cout << "   Known symptoms (severity weight):\n";
    for (int i = 0; i < SYMPTOM_SEED_COUNT; i++) {
        cout << "      " << SYMPTOM_SEEDS[i].name << " (" << SYMPTOM_SEEDS[i].weight << ")\n";
    }
}

// ---------- Level 2: Symptom Scoring Engine ----------
// Reads comma separated symptoms, looks each one up in the hash table,
// adds the weights (+ age bonus) and converts the score to a priority.
void assessSymptoms(const SymptomTable& symptoms, int age,
                    string& listOut, int& scoreOut, int& priorityOut) {
    while (true) {
        string line = readLine("Enter symptoms separated by commas (or type 'list'): ");
        if (toLower(trim(line)) == "list") {
            printSymptomList();
            continue;
        }

        string used[MAX_SYMPTOMS];
        int usedCount = 0, score = 0, maxWeight = 0;
        string joined;

        cout << "   Score breakdown:\n";
        size_t start = 0;
        while (start <= line.size()) {
            size_t comma = line.find(',', start);
            if (comma == string::npos) comma = line.size();
            string token = toLower(trim(line.substr(start, comma - start)));
            start = comma + 1;
            if (token.empty()) continue;

            bool duplicate = false;
            for (int j = 0; j < usedCount; j++)
                if (used[j] == token) duplicate = true;
            if (duplicate) continue;

            if (usedCount == MAX_SYMPTOMS) {
                cout << "      (maximum " << MAX_SYMPTOMS << " symptoms, rest ignored)\n";
                break;
            }

            int w = 0;
            if (!symptoms.getWeight(token, w)) {                  // O(1) lookup
                cout << "      '" << token << "' not recognised (skipped)\n";
                continue;
            }
            used[usedCount++] = token;
            score += w;
            if (w > maxWeight) maxWeight = w;
            if (!joined.empty()) joined += ", ";
            joined += token;
            cout << "      " << token << " (+" << w << ")\n";
        }

        if (usedCount == 0) {
            cout << "   No valid symptom found. Try again (type 'list' to see all).\n";
            continue;
        }

        if (age <= 5 || age >= 65) {
            score += 2;
            cout << "      age bonus (+2)\n";
        }

        listOut = joined;
        scoreOut = score;
        priorityOut = scoreToPriority(score, maxWeight);
        cout << "   Total score " << score << "  ->  PRIORITY " << priorityOut << "\n";
        return;
    }
}

// ---------- Menu actions ----------

// FLOW: CNIC -> hash search -> (new or returning) -> symptoms ->
//       score -> auto priority -> Heap (urgent) or Queue (normal)
void checkInPatient(Hospital& h) {
    cout << "\n--- Patient Check-in ---\n";
    string cnic = readLine("Enter CNIC / ID: ");

    Patient* p = h.table.search(cnic);              // O(1) average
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
        h.table.insert(p);                          // may trigger a rehash
        cout << "   New patient record created.\n";
    }

    string symptomList;
    int score = 0, priority = 5;
    assessSymptoms(h.symptoms, p->age, symptomList, score, priority);

    p->condition = symptomList;
    p->score = score;
    p->priority = priority;
    p->arrivalNo = ++h.arrivalCounter;
    p->lastAgedAt = h.clockTicks;
    p->waiting = true;

    if (p->priority <= URGENT_MAX) {
        h.heap.insert(p);                           // O(log n)
        cout << "   -> added to URGENT heap.\n";
    } else {
        h.queue.enqueue(p);                         // O(1)
        cout << "   -> added to normal OPD queue.\n";
    }
}

// FLOW: heap first (most critical), else OPD queue. After treatment push
//       the visit on the patient's stack, then run AGING for the rest.
void callNextPatient(Hospital& h) {
    cout << "\n--- Doctor: Call Next Patient ---\n";
    Patient* p = nullptr;
    string source;

    if (!h.heap.isEmpty()) {
        p = h.heap.extractMin();                    // O(log n)
        source = "URGENT";
    } else if (!h.queue.isEmpty()) {
        p = h.queue.dequeue();                      // O(1)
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
    p->history.push(v);                             // O(1)
    p->waiting = false;
    cout << "   Visit saved to patient history.\n";

    // Level 2: one patient served = one clock tick -> age everyone still waiting
    h.clockTicks++;
    h.heap.ageAll(h.clockTicks, AGING_INTERVAL);
    h.queue.ageAndPromote(h.clockTicks, AGING_INTERVAL, URGENT_MAX, h.heap);
}

void searchPatient(const Hospital& h) {
    cout << "\n--- Search Patient ---\n";
    string cnic = readLine("Enter CNIC / ID: ");
    Patient* p = h.table.search(cnic);
    if (p == nullptr) {
        cout << "   Patient not found.\n";
        return;
    }
    cout << "   Name: " << p->name << " | Age: " << p->age
         << " | Total visits: " << p->history.size() << "\n";
    if (p->waiting) {
        cout << "   Status: WAITING (Priority " << p->priority
             << ", score " << p->score << ", " << p->condition << ")\n";
    } else {
        cout << "   Status: not in waiting list\n";
    }
}

void viewHistory(const Hospital& h) {
    cout << "\n--- Patient History (latest visit first) ---\n";
    string cnic = readLine("Enter CNIC / ID: ");
    Patient* p = h.table.search(cnic);
    if (p == nullptr) {
        cout << "   Patient not found.\n";
        return;
    }
    cout << "   Patient: " << p->name << "\n";
    p->history.displayAll();
}

void showWaiting(const Hospital& h) {
    cout << "\n--- Waiting List ---\n";
    cout << "URGENT (" << h.heap.getSize() << ") - most critical first:\n";
    h.heap.displayInOrder();
    cout << "NORMAL OPD (" << h.queue.size() << ") - first come first served:\n";
    h.queue.display();
}

// Level 2 - INDEXED HEAP in action: patient's condition changed.
// Hash table finds the patient in O(1); heapIndex finds the heap position,
// so the priority is fixed in O(log n) without scanning the heap.
void changePriority(Hospital& h) {
    cout << "\n--- Update Patient Priority ---\n";
    string cnic = readLine("Enter CNIC / ID: ");
    Patient* p = h.table.search(cnic);              // O(1)
    if (p == nullptr) {
        cout << "   Patient not found.\n";
        return;
    }
    if (!p->waiting) {
        cout << "   " << p->name << " is not in a waiting list.\n";
        return;
    }
    cout << "   " << p->name << " currently has priority " << p->priority << ".\n";
    int np = readInt("New priority (1 = Critical ... 5 = Normal): ", 1, 5);
    if (np == p->priority) {
        cout << "   Priority unchanged.\n";
        return;
    }

    p->priority = np;
    p->lastAgedAt = h.clockTicks;

    if (p->heapIndex != -1) {                       // patient is inside the heap
        if (np <= URGENT_MAX) {
            h.heap.updatePriority(p);               // O(log n) via heapIndex
            cout << "   Priority updated inside the heap in O(log n).\n";
        } else {
            h.heap.removeAt(p->heapIndex);          // O(log n) via heapIndex
            h.queue.enqueue(p);
            cout << "   Patient improved: moved from heap to the normal OPD queue.\n";
        }
    } else {                                        // patient is in the OPD queue
        if (np <= URGENT_MAX) {
            h.queue.remove(p);                      // O(n)
            h.heap.insert(p);                       // O(log n)
            cout << "   Patient worsened: moved from OPD queue to the URGENT heap.\n";
        } else {
            cout << "   Priority updated (patient stays in the OPD queue).\n";
        }
    }
}

void benchmarkMenu() {
    cout << "\n--- Benchmark Mode ---\n"
         << "   Runs on separate random data, your hospital records are not touched.\n";
    int n = readInt("How many patients? (100 - 200000, hospital daily load = 500): ", 100, 200000);
    runBenchmark(n);
}

int main() {
    Hospital h;

    while (true) {
        cout << "\n=========== SMART TRIAGE SYSTEM ===========\n"
             << " 1. Patient check-in\n"
             << " 2. Doctor: call next patient\n"
             << " 3. Search patient by CNIC / ID\n"
             << " 4. View patient history\n"
             << " 5. Show waiting lists\n"
             << " 6. Update patient priority (condition changed)\n"
             << " 7. Hash table statistics\n"
             << " 8. Benchmark mode\n"
             << " 0. Exit\n";
        int choice = readInt("Choice: ", 0, 8);

        switch (choice) {
            case 1: checkInPatient(h); break;
            case 2: callNextPatient(h); break;
            case 3: searchPatient(h); break;
            case 4: viewHistory(h); break;
            case 5: showWaiting(h); break;
            case 6: changePriority(h); break;
            case 7: cout << "\n--- Hash Table Statistics ---\n"; h.table.printStats(); break;
            case 8: benchmarkMenu(); break;
            case 0: cout << "Goodbye!\n"; return 0;
        }
    }
}
