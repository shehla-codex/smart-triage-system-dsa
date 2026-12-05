#pragma once
// ============================================================
//  SymptomTable.h  -  LEVEL 2: Symptom Scoring Engine
//
//  A second hash table (chaining): symptom name -> severity weight.
//  The system looks up every symptom the patient reports in O(1),
//  adds the weights and converts the TOTAL SCORE to a priority
//  (1-5) automatically.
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

class SymptomTable {
private:
    struct Node {
        std::string name;
        int weight;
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

    void insert(const std::string& name, int weight) {
        int idx = hashFunction(name);
        table[idx] = new Node{name, weight, table[idx]};
    }

    // O(1) average
    bool getWeight(const std::string& name, int& weightOut) const {
        int idx = hashFunction(name);
        for (Node* cur = table[idx]; cur != nullptr; cur = cur->next) {
            if (cur->name == name) {
                weightOut = cur->weight;
                return true;
            }
        }
        return false;
    }
};

struct SymptomSeed {
    const char* name;
    int weight;
};

static const SymptomSeed SYMPTOM_SEEDS[] = {
    {"unconscious", 10},      {"not breathing", 10},     {"cardiac arrest", 10},
    {"severe bleeding", 10},  {"stroke symptoms", 10},   {"chest pain", 8},
    {"difficulty breathing", 8}, {"seizure", 8},         {"head injury", 6},
    {"fracture", 5},          {"deep wound", 5},         {"severe abdominal pain", 5},
    {"high fever", 3},        {"vomiting", 2},           {"dizziness", 2},
    {"sprain", 2},            {"headache", 1},           {"cough", 1},
    {"sore throat", 1},       {"cold", 1},               {"rash", 1},
    {"body ache", 1},         {"mild fever", 1},         {"checkup", 0}
};
static const int SYMPTOM_SEED_COUNT = sizeof(SYMPTOM_SEEDS) / sizeof(SYMPTOM_SEEDS[0]);

inline int scoreToPriority(int score, int maxWeight) {
    if (maxWeight >= 10 || score >= 12) return 1;
    if (score >= 8) return 2;
    if (score >= 5) return 3;
    if (score >= 3) return 4;
    return 5;
}
