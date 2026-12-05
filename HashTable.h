#pragma once
// ============================================================
//  HashTable.h  -  Task 2: Fast Patient Search
//  Key = CNIC / ID, Value = Patient*, collisions = CHAINING.
//  LEVEL 2: dynamic REHASHING + collision STATISTICS.
//
//  Why search is O(1) on average:
//  The hash function jumps straight to ONE bucket. With a good
//  hash the keys spread out, so a chain holds about n/m patients
//  (load factor). Rehashing keeps the load factor <= 0.75, so a
//  chain is always short -> constant work -> O(1) average.
//
//  Rehash: when count/size would pass 0.75 the table grows to
//  the next prime >= 2*size and every node is re-linked. One
//  rehash costs O(n), but it happens only after the table has
//  doubled, so the AMORTIZED cost of insert stays O(1).
// ============================================================
#include <iostream>
#include <iomanip>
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
    int rehashCount;
    bool announceRehash;

    // OUR OWN hash function: polynomial hash (base 31) where every
    // character is also weighted by its position, so "123" != "321".
    int hashFunction(const std::string& key) const {
        unsigned long long h = 7;
        for (size_t i = 0; i < key.length(); i++) {
            h = h * 31 + (unsigned char)key[i] * (i + 1);
        }
        return (int)(h % tableSize);
    }

    static bool isPrime(int n) {
        if (n < 2) return false;
        for (int i = 2; (long long)i * i <= n; i++)
            if (n % i == 0) return false;
        return true;
    }
    static int nextPrime(int n) {
        while (!isPrime(n)) n++;
        return n;
    }

    // O(n): bigger table, re-link every node (no new allocations for nodes)
    void rehash() {
        int oldSize = tableSize;
        Node** oldTable = table;

        tableSize = nextPrime(oldSize * 2);
        table = new Node*[tableSize];
        for (int i = 0; i < tableSize; i++) table[i] = nullptr;

        for (int i = 0; i < oldSize; i++) {
            Node* cur = oldTable[i];
            while (cur != nullptr) {
                Node* next = cur->next;
                int idx = hashFunction(cur->data->cnic);   // uses NEW tableSize
                cur->next = table[idx];
                table[idx] = cur;
                cur = next;
            }
        }
        delete[] oldTable;
        rehashCount++;
        if (announceRehash)
            std::cout << "   [REHASH] table grown " << oldSize << " -> " << tableSize << "\n";
    }

public:
    // small start size (prime) so rehashing is easy to see in the demo
    PatientHashTable(int size = 11) : tableSize(size), count(0),
                                      rehashCount(0), announceRehash(true) {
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
    int getTableSize() const { return tableSize; }
    int getRehashCount() const { return rehashCount; }
    void setAnnounceRehash(bool v) { announceRehash = v; }

    // O(1) amortized. Returns false if CNIC already exists.
    bool insert(Patient* p) {
        if (search(p->cnic) != nullptr) return false;
        if ((count + 1) * 4 > tableSize * 3) rehash();      // load factor > 0.75
        int idx = hashFunction(p->cnic);
        Node* n = new Node{p, table[idx]};                  // insert at head of chain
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

    // O(m + n): copies every patient pointer - used for saving
    int collect(Patient** out) const {
        int k = 0;
        for (int i = 0; i < tableSize; i++)
            for (Node* cur = table[i]; cur != nullptr; cur = cur->next) out[k++] = cur->data;
        return k;
    }

    // O(m + n): collision statistics for the demo / report
    void printStats() const {
        int used = 0, longest = 0;
        for (int i = 0; i < tableSize; i++) {
            int len = 0;
            for (Node* cur = table[i]; cur != nullptr; cur = cur->next) len++;
            if (len > 0) used++;
            if (len > longest) longest = len;
        }
        double load = (double)count / tableSize;
        double avgChain = used > 0 ? (double)count / used : 0.0;

        std::cout << "   Patients stored      : " << count << "\n"
                  << "   Table size (buckets) : " << tableSize << "\n"
                  << "   Load factor          : " << std::fixed << std::setprecision(2) << load
                  << "  (rehash above 0.75)\n"
                  << "   Buckets in use       : " << used << " / " << tableSize << "\n"
                  << "   Collisions           : " << (count - used)
                  << "  (patients sharing a bucket)\n"
                  << "   Longest chain        : " << longest << "\n"
                  << "   Avg chain (used)     : " << avgChain << "\n"
                  << "   Rehash count         : " << rehashCount << "\n";
    }
};
