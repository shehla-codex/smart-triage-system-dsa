#pragma once
// ============================================================
//  Queue.h  -  Task 3: Normal OPD Line (FIFO, linked list)
//  First patient in = first patient out.
//  Enqueue (at rear) and Dequeue (from front) are both O(1)
//  because we keep BOTH a front and a rear pointer.
// ============================================================
#include <iostream>
#include "Patient.h"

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
