#pragma once
// ============================================================
//  HashTable.h  -  Task 2: Fast Patient Search
//  Key   = CNIC / ID (string)
//  Value = Patient* (complete record)
//  Collision handling = CHAINING (linked list in every bucket)
//
//  Why search is O(1) on average:
//  The hash function jumps straight to ONE bucket (O(1)).
//  With a good hash, patients spread evenly, so each chain has
//  about n/m patients (load factor). With a fixed, small load
//  factor that is a constant number of comparisons -> O(1).
//  (Worst case O(n) only if every key lands in one bucket.)
//
//  The hash table OWNS the Patient objects and deletes them.
// ============================================================
#include <string>
#include "Patient.h"

class PatientHashTable {
private:
    struct Node {
        Patient* data;
        Node* next;
    };

    Node** table;
    int tableSize;
    int count;

    // OUR OWN hash function:
    // polynomial hash (base 31) where each character is also
    // weighted by its position, so "123" and "321" differ.
    int hashFunction(const std::string& key) const {
        unsigned long long h = 7;
        for (size_t i = 0; i < key.length(); i++) {
            h = h * 31 + (unsigned char)key[i] * (i + 1);
        }
        return (int)(h % tableSize);
    }

public:
    // 211 is a prime number -> spreads keys better
    PatientHashTable(int size = 211) : tableSize(size), count(0) {
        table = new Node*[tableSize];
        for (int i = 0; i < tableSize; i++) table[i] = nullptr;
    }

    ~PatientHashTable() {
        for (int i = 0; i < tableSize; i++) {
            Node* cur = table[i];
            while (cur != nullptr) {
                Node* temp = cur;
                cur = cur->next;
                delete temp->data;
                delete temp;
            }
        }
        delete[] table;
    }

    PatientHashTable(const PatientHashTable&) = delete;
    PatientHashTable& operator=(const PatientHashTable&) = delete;

    int getCount() const { return count; }

    // O(1) average. Returns false if CNIC already exists.
    bool insert(Patient* p) {
        if (search(p->cnic) != nullptr) return false;
        int idx = hashFunction(p->cnic);
        Node* n = new Node{p, table[idx]};   // insert at head of chain
        table[idx] = n;
        count++;
        return true;
    }

    // O(1) average: go to bucket, walk the (short) chain
    Patient* search(const std::string& cnic) const {
        int idx = hashFunction(cnic);
        for (Node* cur = table[idx]; cur != nullptr; cur = cur->next) {
            if (cur->data->cnic == cnic) return cur->data;
        }
        return nullptr;
    }
};
