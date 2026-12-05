#pragma once
// ============================================================
//  MinHeap.h  -  Task 1: Priority Queue (own Min-Heap)
//
//  Smaller priority number = more critical = comes out first.
//  If two patients have the SAME priority, the one who arrived
//  earlier (smaller arrivalNo) comes out first (fair tie-break).
//
//  Why Insert / Delete are O(log n):
//  The heap is a complete binary tree, so its height is
//  floor(log2 n). Insert sifts the new node UP at most one
//  path (height steps). Delete moves the last node to the root
//  and sifts it DOWN at most one path (height steps).
//  Each step is O(1) -> total O(log n).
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
        if (a->priority != b->priority) return a->priority < b->priority;
        return a->arrivalNo < b->arrivalNo;
    }

    void swapPtr(int i, int j) {
        Patient* t = arr[i];
        arr[i] = arr[j];
        arr[j] = t;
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
        heapifyUp(size);
        size++;
    }

    // O(1)
    Patient* peek() const { return isEmpty() ? nullptr : arr[0]; }

    // O(log n): removes and returns the most critical patient
    Patient* extractMin() {
        if (isEmpty()) return nullptr;
        Patient* top = arr[0];
        arr[0] = arr[size - 1];
        size--;
        if (size > 0) heapifyDown(0);
        return top;
    }

    // O(n log n): shows waiting patients in serving order.
    // Works on a temporary heap so the real heap is not changed.
    void displayInOrder() const {
        if (isEmpty()) {
            std::cout << "   (none)\n";
            return;
        }
        PriorityHeap temp(size + 1);
        for (int i = 0; i < size; i++) temp.insert(arr[i]);
        while (!temp.isEmpty()) printPatientLine(temp.extractMin());
    }
};
