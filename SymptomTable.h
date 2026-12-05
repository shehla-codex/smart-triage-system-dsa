#pragma once
// ============================================================
//  SymptomTable.h  -  LEVEL 2: Symptom Scoring Engine
//                     LEVEL 3: every symptom also knows its department
//
//  A second hash table (chaining): symptom name -> (weight, dept).
//  Every symptom the patient reports is looked up in O(1), the
//  weights are added and the TOTAL SCORE becomes a priority (1-5).
//  The department comes from the most severe symptom reported.
//  Priority 1 (critical) always goes to Emergency.
//
//  Score -> Priority
//    any symptom with weight 10, or score >= 12  -> 1 (Critical)
//    score 8..11                                 -> 2
//    score 5..7                                  -> 3
//    score 3..4                                  -> 4
//    score 0..2                                  -> 5 (Normal)
//  Age bonus: children (<= 5) and elderly (>= 65) get +2 score.
// ============================================================
#include <string>
#include "Patient.h"

class SymptomTable {
private:
    struct Node {
        std::string name;
        int weight;
        int dept;
        Node* next;
    };
    Node** table;
    int tableSize;

    int hashFunction(const std::string& key) const {
        unsigned long long h = 5381;
        for (size_t i = 0; i < key.length(); i++)
            h = h * 33 + (unsigned char)key[i];
        return (int)(h % tableSize);
    }

public:
    SymptomTable(int size = 53) : tableSize(size) {
        table = new Node*[tableSize];
        for (int i = 0; i < tableSize; i++) table[i] = nullptr;
    }
    ~SymptomTable() {
        for (int i = 0; i < tableSize; i++) {
            Node* cur = table[i];
            while (cur != nullptr) {
                Node* temp = cur;
                cur = cur->next;
                delete temp;
            }
        }
        delete[] table;
    }
    SymptomTable(const SymptomTable&) = delete;
    SymptomTable& operator=(const SymptomTable&) = delete;

    void insert(const std::string& name, int weight, int dept) {
        int idx = hashFunction(name);
        table[idx] = new Node{name, weight, dept, table[idx]};
    }

    // O(1) average
    bool lookup(const std::string& name, int& weightOut, int& deptOut) const {
        int idx = hashFunction(name);
        for (Node* cur = table[idx]; cur != nullptr; cur = cur->next) {
            if (cur->name == name) {
                weightOut = cur->weight;
                deptOut = cur->dept;
                return true;
            }
        }
        return false;
    }
};

struct SymptomSeed {
    const char* name;
    int weight;
    int dept;
};

static const SymptomSeed SYMPTOM_SEEDS[] = {
    {"unconscious", 10, DEPT_EMERGENCY},       {"not breathing", 10, DEPT_EMERGENCY},
    {"cardiac arrest", 10, DEPT_EMERGENCY},    {"severe bleeding", 10, DEPT_EMERGENCY},
    {"stroke symptoms", 10, DEPT_EMERGENCY},   {"chest pain", 8, DEPT_CARDIOLOGY},
    {"difficulty breathing", 8, DEPT_CARDIOLOGY}, {"seizure", 8, DEPT_EMERGENCY},
    {"head injury", 6, DEPT_EMERGENCY},        {"fracture", 5, DEPT_EMERGENCY},
    {"deep wound", 5, DEPT_EMERGENCY},         {"severe abdominal pain", 5, DEPT_EMERGENCY},
    {"high fever", 3, DEPT_GENERAL},           {"vomiting", 2, DEPT_GENERAL},
    {"dizziness", 2, DEPT_CARDIOLOGY},         {"sprain", 2, DEPT_GENERAL},
    {"headache", 1, DEPT_GENERAL},             {"cough", 1, DEPT_GENERAL},
    {"sore throat", 1, DEPT_GENERAL},          {"cold", 1, DEPT_GENERAL},
    {"rash", 1, DEPT_GENERAL},                 {"body ache", 1, DEPT_GENERAL},
    {"mild fever", 1, DEPT_GENERAL},           {"checkup", 0, DEPT_GENERAL}
};
static const int SYMPTOM_SEED_COUNT = sizeof(SYMPTOM_SEEDS) / sizeof(SYMPTOM_SEEDS[0]);

inline int scoreToPriority(int score, int maxWeight) {
    if (maxWeight >= 10 || score >= 12) return 1;
    if (score >= 8) return 2;
    if (score >= 5) return 3;
    if (score >= 3) return 4;
    return 5;
}
