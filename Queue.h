#pragma once
// ============================================================
//  Queue.h  -  Task 3: Normal OPD Line (FIFO, linked list)
//  Enqueue (rear) and Dequeue (front) are O(1) because we keep
//  BOTH a front and a rear pointer.
//  LEVEL 2: remove() and ageAndPromote() (aging support).
// ============================================================
#include <iostream>
#include "Patient.h"
#include "MinHeap.h"

class OPDQueue {
private:
    struct Node {
        Patient* data;
        Node* next;
    };
    Node* front;
    Node* rear;
    int count;

public:
    OPDQueue() : front(nullptr), rear(nullptr), count(0) {}

    ~OPDQueue() {   // deletes nodes only, NOT patients
        while (front != nullptr) {
            Node* temp = front;
            front = front->next;
            delete temp;
        }
    }

    OPDQueue(const OPDQueue&) = delete;
    OPDQueue& operator=(const OPDQueue&) = delete;

    bool isEmpty() const { return front == nullptr; }
    int size() const { return count; }

    // O(1): who is at the front (without removing)
    Patient* peek() const { return front ? front->data : nullptr; }

    // O(n): copies patient pointers in queue order - used for saving
    int collect(Patient** out) const {
        int i = 0;
        for (Node* cur = front; cur != nullptr; cur = cur->next) out[i++] = cur->data;
        return i;
    }

    // O(1)
    void enqueue(Patient* p) {
        Node* n = new Node{p, nullptr};
        if (rear == nullptr) front = rear = n;
        else { rear->next = n; rear = n; }
        count++;
    }

    // O(1)
    Patient* dequeue() {
        if (isEmpty()) return nullptr;
        Node* temp = front;
        Patient* p = temp->data;
        front = front->next;
        if (front == nullptr) rear = nullptr;
        delete temp;
        count--;
        return p;
    }

    // O(n): remove one specific patient from anywhere in the queue
    bool remove(Patient* target) {
        Node* prev = nullptr;
        Node* cur = front;
        while (cur != nullptr) {
            if (cur->data == target) {
                if (prev) prev->next = cur->next; else front = cur->next;
                if (cur == rear) rear = prev;
                delete cur;
                count--;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    // LEVEL 2 - Aging, O(n): one walk through the queue.
    // Patients who waited >= interval get priority - 1. If their new
    // priority is urgent (<= urgentMax) they leave the queue and enter
    // the heap. Returns how many patients were promoted to the heap.
    int ageAndPromote(long now, long interval, int urgentMax, PriorityHeap& heap) {
        int promoted = 0;
        Node* prev = nullptr;
        Node* cur = front;
        while (cur != nullptr) {
            Patient* p = cur->data;
            Node* next = cur->next;
            if (p->priority > 1 && now - p->lastAgedAt >= interval) {
                int old = p->priority;
                p->priority--;
                p->lastAgedAt = now;
                std::cout << "   [AGING] " << p->name << ": priority "
                          << old << " -> " << p->priority;
                if (p->priority <= urgentMax) {
                    std::cout << "  (moved to URGENT heap)\n";
                    if (prev) prev->next = next; else front = next;
                    if (cur == rear) rear = prev;
                    delete cur;
                    count--;
                    heap.insert(p);
                    promoted++;
                    cur = next;
                    continue;               // prev stays the same
                }
                std::cout << "\n";
            }
            prev = cur;
            cur = next;
        }
        return promoted;
    }

    // O(n)
    void display() const {
        if (isEmpty()) {
            std::cout << "   (none)\n";
            return;
        }
        for (Node* cur = front; cur != nullptr; cur = cur->next)
            printPatientLine(cur->data);
    }
};
