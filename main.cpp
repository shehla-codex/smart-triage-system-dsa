// ============================================================
//  Smart Triage System - City Hospital Rawalpindi
//  LEVEL 1 (core)   : Heap + Hash Table + Queue + Stack
//  LEVEL 2 (add-on) : Symptom Scoring, Indexed Heap, Aging,
//                     Rehashing + Stats, Benchmark Mode
//  LEVEL 3 (extras) : Multi-Department + Doctor roster,
//                     Undo (stack of snapshots), Save / Load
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
#include "DoctorRoster.h"
#include "Hospital.h"
#include "UndoStack.h"
#include "Storage.h"
#include "Benchmark.h"

using namespace std;

const int MAX_SYMPTOMS = 10;
const char* const SAVE_FILE = "triage_data.txt";

// ---------- Input helpers ----------
// Thrown when the input stream is closed (Ctrl+Z / Ctrl+D), so the program
// can save and leave cleanly instead of looping forever.
struct InputClosed {};

string readLine(const string& prompt) {
    string s;
    while (true) {
        cout << prompt;
        if (!getline(cin, s)) throw InputClosed();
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
    cout << "   Known symptoms (severity weight, department):\n";
    for (int i = 0; i < SYMPTOM_SEED_COUNT; i++) {
        cout << "      " << SYMPTOM_SEEDS[i].name << " (" << SYMPTOM_SEEDS[i].weight
             << ", " << DEPT_NAMES[SYMPTOM_SEEDS[i].dept] << ")\n";
    }
}

// ---------- Symptom Scoring Engine (Level 2) + department (Level 3) ----------
void assessSymptoms(const SymptomTable& symptoms, int age, string& listOut,
                    int& scoreOut, int& priorityOut, int& deptOut) {
    while (true) {
        string line = readLine("Enter symptoms separated by commas (or type 'list'): ");
        if (toLower(trim(line)) == "list") {
            printSymptomList();
            continue;
        }

        string used[MAX_SYMPTOMS];
        int usedCount = 0, score = 0, maxWeight = 0;
        int bestWeight = -1, bestDept = DEPT_GENERAL;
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

            int w = 0, d = 0;
            if (!symptoms.lookup(token, w, d)) {                  // O(1) lookup
                cout << "      '" << token << "' not recognised (skipped)\n";
                continue;
            }
            used[usedCount++] = token;
            score += w;
            if (w > maxWeight) maxWeight = w;
            if (w > bestWeight) { bestWeight = w; bestDept = d; }  // most severe symptom decides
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
        deptOut = (priorityOut == 1) ? DEPT_EMERGENCY : bestDept;   // critical -> Emergency
        cout << "   Total score " << score << "  ->  PRIORITY " << priorityOut
             << "  ->  " << DEPT_NAMES[deptOut] << " department\n";
        return;
    }
}

// ---------- Menu actions ----------
// Actions that can change data return true when they really changed something.
// Only then does main() push an Undo snapshot.

// FLOW: CNIC -> hash search -> (new or returning) -> symptoms -> score ->
//       priority + department -> that department's Heap (urgent) or Queue
bool checkInPatient(Hospital& h) {
    cout << "\n--- Patient Check-in ---\n";
    string cnic = readLine("Enter CNIC / ID: ");

    Patient* p = h.table.search(cnic);              // O(1) average
    if (p != nullptr) {
        if (p->waiting) {
            cout << "   " << p->name << " is already waiting in the "
                 << DEPT_NAMES[p->dept] << " department.\n";
            return false;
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
    int score = 0, priority = 5, dept = DEPT_GENERAL;
    assessSymptoms(h.symptoms, p->age, symptomList, score, priority, dept);

    p->condition = symptomList;
    p->score = score;
    p->priority = priority;
    p->dept = dept;
    p->arrivalNo = ++h.arrivalCounter;
    p->lastAgedAt = h.clockTicks;
    p->waiting = true;
    addToWaiting(h, p);

    cout << "   -> " << DEPT_NAMES[dept] << ": added to "
         << (priority <= URGENT_MAX ? "URGENT heap." : "normal OPD queue.") << "\n";
    return true;
}

// "Auto" mode: the department whose waiting patient is the most critical overall.
int pickAutoDepartment(Hospital& h) {
    int best = -1;
    for (int d = 0; d < DEPT_COUNT; d++) {
        if (h.depts[d].heap.isEmpty()) continue;
        if (best == -1 || PriorityHeap::moreUrgent(h.depts[d].heap.peek(), h.depts[best].heap.peek()))
            best = d;
    }
    if (best != -1) return best;
    for (int d = 0; d < DEPT_COUNT; d++) {                 // no urgent patients anywhere:
        if (h.depts[d].queue.isEmpty()) continue;          // longest-waiting OPD patient
        if (best == -1 || h.depts[d].queue.peek()->arrivalNo < h.depts[best].queue.peek()->arrivalNo)
            best = d;
    }
    return best;
}

// FLOW: choose department -> heap first (most critical), else OPD queue ->
//       next doctor of that department (circular roster) -> visit pushed on
//       the patient's stack -> aging for everyone still waiting.
bool callNextPatient(Hospital& h) {
    cout << "\n--- Doctor: Call Next Patient ---\n";
    for (int d = 0; d < DEPT_COUNT; d++) {
        cout << "   " << (d + 1) << ". " << h.depts[d].name << "  (urgent "
             << h.depts[d].heap.getSize() << ", OPD " << h.depts[d].queue.size() << ")\n";
    }
    cout << "   4. Auto: most critical patient in ANY department\n";
    int choice = readInt("Choice: ", 1, 4);

    int d = (choice == 4) ? pickAutoDepartment(h) : choice - 1;
    if (d == -1) {
        cout << "   No patients are waiting in any department.\n";
        return false;
    }

    Department& dep = h.depts[d];
    Patient* p = nullptr;
    string source;
    if (!dep.heap.isEmpty()) {
        p = dep.heap.extractMin();                  // O(log n)
        source = "URGENT";
    } else if (!dep.queue.isEmpty()) {
        p = dep.queue.dequeue();                    // O(1)
        source = "OPD";
    }
    if (p == nullptr) {
        cout << "   No patients are waiting in " << dep.name << ".\n";
        return false;
    }

    string doctor = dep.doctors.callNext() + " (" + dep.name + ")";   // O(1) circular
    cout << "   " << doctor << " is now seeing (" << source << "):\n";
    printPatientLine(p);

    string diagnosis = readLine("Doctor's diagnosis / note: ");
    Visit v = { currentDateTime(), diagnosis, p->priority, doctor };
    p->history.push(v);                             // O(1)
    p->waiting = false;
    cout << "   Visit saved to patient history.\n";

    h.clockTicks++;                                 // one patient served = one tick
    runAging(h);
    return true;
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
        cout << "   Status: WAITING in " << DEPT_NAMES[p->dept] << " (Priority " << p->priority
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
    cout << "\n--- Waiting Lists ---\n";
    for (int d = 0; d < DEPT_COUNT; d++) {
        const Department& dep = h.depts[d];
        cout << "\n== " << dep.name << " (next doctor: " << dep.doctors.peekNext() << ") ==\n";
        cout << "URGENT (" << dep.heap.getSize() << ") - most critical first:\n";
        dep.heap.displayInOrder();
        cout << "NORMAL OPD (" << dep.queue.size() << ") - first come first served:\n";
        dep.queue.display();
    }
}

// Indexed Heap in action. Hash table finds the patient in O(1); heapIndex finds
// the heap position, so the priority is fixed in O(log n) without scanning.
// A patient who becomes priority 1 is moved to Emergency.
bool changePriority(Hospital& h) {
    cout << "\n--- Update Patient Priority ---\n";
    string cnic = readLine("Enter CNIC / ID: ");
    Patient* p = h.table.search(cnic);              // O(1)
    if (p == nullptr) {
        cout << "   Patient not found.\n";
        return false;
    }
    if (!p->waiting) {
        cout << "   " << p->name << " is not in a waiting list.\n";
        return false;
    }
    cout << "   " << p->name << " (" << DEPT_NAMES[p->dept] << ") currently has priority "
         << p->priority << ".\n";
    int np = readInt("New priority (1 = Critical ... 5 = Normal): ", 1, 5);
    if (np == p->priority) {
        cout << "   Priority unchanged.\n";
        return false;
    }

    int oldDept = p->dept;
    int newDept = (np == 1) ? DEPT_EMERGENCY : p->dept;
    bool wasHeap = (p->heapIndex != -1);
    bool wantHeap = (np <= URGENT_MAX);

    p->priority = np;
    p->lastAgedAt = h.clockTicks;

    if (newDept == oldDept && wasHeap && wantHeap) {
        h.depts[oldDept].heap.updatePriority(p);    // O(log n) via heapIndex
        cout << "   Priority updated inside the heap in O(log n).\n";
    } else if (newDept == oldDept && !wasHeap && !wantHeap) {
        cout << "   Priority updated (patient keeps his place in the OPD queue).\n";
    } else {
        removeFromWaiting(h, p);                    // uses the OLD department
        p->dept = newDept;
        addToWaiting(h, p);
        if (newDept != oldDept)
            cout << "   Critical: moved from " << DEPT_NAMES[oldDept] << " to Emergency.\n";
        else if (wasHeap)
            cout << "   Patient improved: moved from heap to the normal OPD queue.\n";
        else
            cout << "   Patient worsened: moved from OPD queue to the URGENT heap.\n";
    }
    return true;
}

void benchmarkMenu() {
    cout << "\n--- Benchmark Mode ---\n"
         << "   Runs on separate random data, your hospital records are not touched.\n";
    int n = readInt("How many patients? (100 - 200000, hospital daily load = 500): ", 100, 200000);
    runBenchmark(n);
}

// ---------- Level 3: Undo / Save / Load ----------

// Runs an action; if it changed data, the state BEFORE it is pushed on the undo stack.
void runUndoable(Hospital* h, UndoStack& undo, const string& label, bool (*action)(Hospital&)) {
    string before = serialize(*h);
    if (action(*h)) undo.push(label, before);
}

void undoLast(Hospital*& h, UndoStack& undo) {
    cout << "\n--- Undo ---\n";
    string label, snapshot;
    if (!undo.pop(label, snapshot)) {
        cout << "   Nothing to undo.\n";
        return;
    }
    Hospital* restored = new Hospital();
    string err;
    if (!deserialize(*restored, snapshot, err)) {
        delete restored;
        cout << "   Undo failed: " << err << "\n";
        return;
    }
    delete h;
    h = restored;
    cout << "   Undone: " << label << "\n";
    if (undo.size() > 0) cout << "   (next undo would reverse: " << undo.peekLabel() << ")\n";
}

void saveData(const Hospital& h) {
    if (saveToFile(h, SAVE_FILE))
        cout << "   Saved " << h.table.getCount() << " patient(s) to " << SAVE_FILE << "\n";
    else
        cout << "   ERROR: could not write " << SAVE_FILE << "\n";
}

void loadData(Hospital*& h, UndoStack& undo) {
    cout << "\n--- Load Data ---\n";
    Hospital* fresh = new Hospital();
    string err;
    LoadResult r = loadFromFile(*fresh, SAVE_FILE, err);
    if (r == LOAD_NO_FILE) {
        cout << "   No save file found (" << SAVE_FILE << ").\n";
        delete fresh;
    } else if (r == LOAD_ERROR) {
        cout << "   Load failed: " << err << ". Current data is unchanged.\n";
        delete fresh;
    } else {
        undo.push("Load from file", serialize(*h));
        delete h;
        h = fresh;
        cout << "   Loaded " << h->table.getCount() << " patient(s) from " << SAVE_FILE << "\n";
    }
}

int main() {
    Hospital* h = new Hospital();
    UndoStack undo;

    // automatic load at start-up
    {
        Hospital* fresh = new Hospital();
        string err;
        LoadResult r = loadFromFile(*fresh, SAVE_FILE, err);
        if (r == LOAD_OK) {
            delete h;
            h = fresh;
            cout << "Loaded saved data: " << h->table.getCount() << " patient(s) from "
                 << SAVE_FILE << "\n";
        } else {
            delete fresh;
            if (r == LOAD_ERROR)
                cout << "Warning: could not read " << SAVE_FILE << " (" << err
                     << "). Starting with an empty system.\n";
        }
    }

    try {
    while (true) {
        cout << "\n=========== SMART TRIAGE SYSTEM ===========\n"
             << "  1. Patient check-in\n"
             << "  2. Doctor: call next patient\n"
             << "  3. Search patient by CNIC / ID\n"
             << "  4. View patient history\n"
             << "  5. Show waiting lists (all departments)\n"
             << "  6. Update patient priority (condition changed)\n"
             << "  7. Hash table statistics\n"
             << "  8. Benchmark mode\n"
             << "  9. Undo last action\n"
             << " 10. Save data to file\n"
             << " 11. Load data from file\n"
             << "  0. Save & Exit\n";
        int choice = readInt("Choice: ", 0, 11);

        switch (choice) {
            case 1: runUndoable(h, undo, "Patient check-in", checkInPatient); break;
            case 2: runUndoable(h, undo, "Call next patient", callNextPatient); break;
            case 3: searchPatient(*h); break;
            case 4: viewHistory(*h); break;
            case 5: showWaiting(*h); break;
            case 6: runUndoable(h, undo, "Priority change", changePriority); break;
            case 7: cout << "\n--- Hash Table Statistics ---\n"; h->table.printStats(); break;
            case 8: benchmarkMenu(); break;
            case 9: undoLast(h, undo); break;
            case 10: saveData(*h); break;
            case 11: loadData(h, undo); break;
            case 0:
                saveData(*h);
                cout << "Goodbye!\n";
                delete h;
                return 0;
        }
    }
    } catch (const InputClosed&) {
        cout << "\nInput closed. Saving and exiting.\n";
        saveData(*h);
        delete h;
        return 0;
    }
}
