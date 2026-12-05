#pragma once
// ============================================================
//  Stack.h  -  Task 4: Patient Visit History (Linked-List Stack)
//  LIFO: last visit is on top, so it is shown first.
//  Push / Pop / Peek are all O(1).
//  LEVEL 3: every visit also remembers which doctor treated it.
// ============================================================
#include <iostream>
#include <string>

struct Visit {
    std::string date;       // when the patient was treated
    std::string diagnosis;  // doctor's note
    int priority;           // priority at that visit (1-5)
    std::string doctor;     // doctor + department (Level 3)
};

class VisitStack {
private:
    struct Node {
        Visit data;
        Node* next;
    };
    Node* topNode;
    int count;

public:
    VisitStack() : topNode(nullptr), count(0) {}

    ~VisitStack() {
        while (topNode != nullptr) {
            Node* temp = topNode;
            topNode = topNode->next;
            delete temp;
        }
    }

    // Stack is owned by one Patient, so copying is not allowed.
    VisitStack(const VisitStack&) = delete;
    VisitStack& operator=(const VisitStack&) = delete;

    bool isEmpty() const { return topNode == nullptr; }
    int size() const { return count; }

    // O(1): new node becomes the top
    void push(const Visit& v) {
        Node* n = new Node{v, topNode};
        topNode = n;
        count++;
    }

    // O(1): remove and return the latest visit
    bool pop(Visit& out) {
        if (isEmpty()) return false;
        Node* temp = topNode;
        out = temp->data;
        topNode = topNode->next;
        delete temp;
        count--;
        return true;
    }

    // O(1): look at the latest visit without removing it
    bool peek(Visit& out) const {
        if (isEmpty()) return false;
        out = topNode->data;
        return true;
    }

    // O(k): copies visits into an array, OLDEST first (used for saving to file)
    void toArray(Visit* out) const {
        int i = count - 1;
        for (Node* cur = topNode; cur != nullptr; cur = cur->next) out[i--] = cur->data;
    }

    // O(k): prints from top (latest) to bottom (oldest)
    void displayAll() const {
        if (isEmpty()) {
            std::cout << "   No previous visits.\n";
            return;
        }
        int i = 1;
        for (Node* cur = topNode; cur != nullptr; cur = cur->next) {
            std::cout << "   " << i++ << ". [" << cur->data.date << "]"
                      << "  Priority " << cur->data.priority
                      << "  |  " << cur->data.diagnosis;
            if (!cur->data.doctor.empty()) std::cout << "  |  " << cur->data.doctor;
            std::cout << "\n";
        }
    }
};
