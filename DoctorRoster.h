#pragma once
// ============================================================
//  DoctorRoster.h  -  LEVEL 3: doctors of one department
//  A CIRCULAR QUEUE (array + wrap-around index). callNext() gives
//  the next doctor in turn and moves on, so every doctor gets
//  patients fairly (round-robin). callNext is O(1).
// ============================================================
#include <string>

class DoctorRoster {
private:
    static const int MAX_DOCTORS = 8;
    std::string names[MAX_DOCTORS];
    int count;
    int nextIdx;

public:
    DoctorRoster() : count(0), nextIdx(0) {}

    void add(const std::string& name) {
        if (count < MAX_DOCTORS) names[count++] = name;
    }

    // O(1): returns the doctor whose turn it is, then advances (circular)
    std::string callNext() {
        if (count == 0) return "No doctor";
        std::string n = names[nextIdx];
        nextIdx = (nextIdx + 1) % count;
        return n;
    }

    std::string peekNext() const {
        return count == 0 ? std::string("No doctor") : names[nextIdx];
    }

    int getIndex() const { return nextIdx; }
    bool setIndex(int i) {
        if (i < 0 || (count > 0 && i >= count)) return false;
        nextIdx = i;
        return true;
    }
};
