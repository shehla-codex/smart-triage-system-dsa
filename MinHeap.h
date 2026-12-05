#pragma once
// ============================================================
//  MinHeap.h  -  Task 1: Priority Queue (own Min-Heap)
//  LEVEL 2: INDEXED HEAP + AGING
//
//  Smaller priority number = more critical = comes out first.
//  Same priority -> earlier arrival (smaller arrivalNo) first.
//
//  Why Insert / Delete are O(log n):
//  The heap is a complete binary tree, so its height is
//  floor(log2 n). Insert sifts the new node UP one path,
//  Delete moves the last node to the root and sifts it DOWN
//  one path. Each step is O(1) -> O(log n) total.
//
//  INDEXED HEAP: every Patient remembers its own position in
//  the array (heapIndex), and swapPtr() keeps it up to date.
//  So after the Hash Table finds a patient by CNIC in O(1), we
//  can change / remove that patient inside the heap in O(log n)
//  without scanning the heap (which would be O(n)).
// ============================================================
#include <iostream>
#include "Patient.h"

class PriorityHeap {
private:
    Patient** arr;
    int size;
    int capacity;

    // true if a should be served before b
    bool higher(const Patient* a, const Patient* b) const {
        return moreUrgent(a, b);
    }

    // swaps two nodes AND keeps heapIndex correct (this is the "index")
    void swapPtr(int i, int j) {
        Patient* t = arr[i];
        arr[i] = arr[j];
        arr[j] = t;
        arr[i]->heapIndex = i;
        arr[j]->heapIndex = j;
    }

    void heapifyUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (higher(arr[i], arr[parent])) {
                swapPtr(i, parent);
                i = parent;
            } else break;
        }
    }

    void heapifyDown(int i) {
        while (true) {
            int l = 2 * i + 1, r = 2 * i + 2, best = i;
            if (l < size && higher(arr[l], arr[best])) best = l;
            if (r < size && higher(arr[r], arr[best])) best = r;
            if (best == i) break;
            swapPtr(i, best);
            i = best;
        }
    }

    // Doubles the array when full (amortized O(1))
    void grow() {
        int newCap = capacity * 2;
        Patient** bigger = new Patient*[newCap];
        for (int i = 0; i < size; i++) bigger[i] = arr[i];
        delete[] arr;
        arr = bigger;
        capacity = newCap;
    }

public:
    // LEVEL 3: public so the system can compare the tops of different
    // department heaps ("Auto" mode = most critical patient overall).
    static bool moreUrgent(const Patient* a, const Patient* b) {
        if (a->priority != b->priority) return a->priority < b->priority;
        return a->arrivalNo < b->arrivalNo;
    }

    PriorityHeap(int cap = 16) : size(0), capacity(cap) {
        arr = new Patient*[capacity];
    }
    ~PriorityHeap() { delete[] arr; }   // does NOT delete patients (hash table owns them)

    PriorityHeap(const PriorityHeap&) = delete;
    PriorityHeap& operator=(const PriorityHeap&) = delete;

    bool isEmpty() const { return size == 0; }
    int getSize() const { return size; }

    // O(log n)
    void insert(Patient* p) {
        if (size == capacity) grow();
        arr[size] = p;
        p->heapIndex = size;
        size++;
        heapifyUp(size - 1);
    }

    // O(1)
    Patient* peek() const { return isEmpty() ? nullptr : arr[0]; }

    // O(log n): removes and returns the most critical patient
    Patient* extractMin() {
        if (isEmpty()) return nullptr;
        Patient* top = arr[0];
        top->heapIndex = -1;
        size--;
        if (size > 0) {
            arr[0] = arr[size];
            arr[0]->heapIndex = 0;
            heapifyDown(0);
        }
        return top;
    }

    // ---------------- LEVEL 2: Indexed Heap operations ----------------

    // O(log n): call AFTER changing p->priority. Uses p->heapIndex,
    // so no searching is needed. (A decrease moves up, an increase moves down.)
    bool updatePriority(Patient* p) {
        int i = p->heapIndex;
        if (i < 0 || i >= size || arr[i] != p) return false;
        heapifyUp(i);
        heapifyDown(p->heapIndex);
        return true;
    }

    // O(log n): remove ANY patient from the middle of the heap
    Patient* removeAt(int i) {
        if (i < 0 || i >= size) return nullptr;
        Patient* removed = arr[i];
        removed->heapIndex = -1;
        size--;
        if (i != size) {
            Patient* moved = arr[size];
            arr[i] = moved;
            moved->heapIndex = i;
            heapifyUp(i);
            heapifyDown(moved->heapIndex);
        }
        return removed;
    }

    // ---------------- LEVEL 2: Aging (anti-starvation) ----------------
    // O(n): every patient who has waited >= interval gets priority - 1
    // (more critical) and sifts up. Each element is visited exactly once
    // because anything swapped down comes from an already-visited index.
    int ageAll(long now, long interval) {
        int changed = 0;
        for (int i = 0; i < size; i++) {
            Patient* p = arr[i];
            if (p->priority > 1 && now - p->lastAgedAt >= interval) {
                int old = p->priority;
                p->priority--;
                p->lastAgedAt = now;
                changed++;
                std::cout << "   [AGING] " << p->name << ": priority "
                          << old << " -> " << p->priority << "\n";
                heapifyUp(p->heapIndex);
            }
        }
        return changed;
    }

    // O(n): copies all patient pointers (any order) - used for saving
    int collect(Patient** out) const {
        for (int i = 0; i < size; i++) out[i] = arr[i];
        return size;
    }

    // Shows waiting patients in serving order WITHOUT touching the heap
    // (insertion sort on a copy; display only, so O(n^2) is fine here).
    void displayInOrder() const {
        if (isEmpty()) {
            std::cout << "   (none)\n";
            return;
        }
        Patient** tmp = new Patient*[size];
        for (int i = 0; i < size; i++) tmp[i] = arr[i];
        for (int i = 1; i < size; i++) {
            Patient* key = tmp[i];
            int j = i - 1;
            while (j >= 0 && higher(key, tmp[j])) {
                tmp[j + 1] = tmp[j];
                j--;
            }
            tmp[j + 1] = key;
        }
        for (int i = 0; i < size; i++) printPatientLine(tmp[i]);
        delete[] tmp;
    }
};
