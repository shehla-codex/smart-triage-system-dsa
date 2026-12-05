#pragma once
// ============================================================
//  UndoStack.h  -  LEVEL 3: Undo using a STACK of snapshots
//
//  Before every action that changes data (check-in, call next,
//  priority change, load) the system saves a snapshot of the whole
//  hospital as text and PUSHES it here. "Undo" POPS the latest
//  snapshot and restores it. (Memento pattern.)
//
//  Bounded stack: array of 20 slots used as a circular buffer, so
//  the newest 20 actions can be undone and the oldest is dropped.
//  Push / Pop are O(1) pointer moves + O(S) to copy a snapshot of
//  size S. Because the snapshot holds EVERYTHING, undo also
//  reverses aging, doctor rotation and visit history correctly.
// ============================================================
#include <string>

class UndoStack {
private:
    static const int MAX = 20;
    std::string labels[MAX];
    std::string snapshots[MAX];
    int topIdx;
    int count;

public:
    UndoStack() : topIdx(MAX - 1), count(0) {}

    int size() const { return count; }

    void push(const std::string& label, const std::string& snapshot) {
        topIdx = (topIdx + 1) % MAX;
        labels[topIdx] = label;
        snapshots[topIdx] = snapshot;
        if (count < MAX) count++;
    }

    bool pop(std::string& labelOut, std::string& snapshotOut) {
        if (count == 0) return false;
        labelOut = labels[topIdx];
        snapshotOut = snapshots[topIdx];
        labels[topIdx].clear();
        snapshots[topIdx].clear();
        topIdx = (topIdx - 1 + MAX) % MAX;
        count--;
        return true;
    }

    // label of the action that Undo would reverse (without removing it)
    std::string peekLabel() const { return count == 0 ? std::string("") : labels[topIdx]; }
};
