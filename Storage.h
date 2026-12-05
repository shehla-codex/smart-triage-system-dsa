#pragma once
// ============================================================
//  Storage.h  -  LEVEL 3: Save / Load (plain text file)
//
//  The same text format is used for
//    1) the save file  (triage_data.txt)
//    2) the Undo snapshots (kept in memory)
//
//  Format (one record per line, fields separated by '|'):
//    SMARTTRIAGE|1
//    META|arrivalCounter|clockTicks|doctorIdx(dept0)|doctorIdx(dept1)|doctorIdx(dept2)
//    P|cnic|name|age|symptoms|score|priority|arrivalNo|waiting|dept|lastAgedAt|visitCount
//    V|date|diagnosis|priority|doctor          (visitCount lines, oldest first)
//    HEAP|dept|cnic|cnic|...                    (patients waiting in that heap)
//    QUEUE|dept|cnic|cnic|...                   (patients in FIFO order)
//    END
//
//  Complexity: save and load are O(n + total visits).
//  Loading rebuilds every structure with the normal insert
//  operations, so Heap, Hash Table, Queue and Stack are all valid.
// ============================================================
#include <string>
#include <sstream>
#include <fstream>
#include <cstdlib>
#include "Hospital.h"

enum LoadResult { LOAD_NO_FILE, LOAD_OK, LOAD_ERROR };

namespace storage {

// '|' and line breaks would break the file format, so replace them
inline std::string clean(std::string s) {
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] == '|' || s[i] == '\n' || s[i] == '\r') s[i] = ' ';
    return s;
}

// splits a line at '|' (empty fields are kept). Caller must delete[].
inline std::string* splitLine(const std::string& line, int& count) {
    count = 1;
    for (size_t i = 0; i < line.size(); i++)
        if (line[i] == '|') count++;
    std::string* parts = new std::string[count];
    int n = 0;
    size_t start = 0;
    while (true) {
        size_t bar = line.find('|', start);
        if (bar == std::string::npos) {
            parts[n++] = line.substr(start);
            break;
        }
        parts[n++] = line.substr(start, bar - start);
        start = bar + 1;
    }
    return parts;
}

inline bool toLong(const std::string& s, long& out) {
    if (s.empty()) return false;
    char* end = nullptr;
    out = strtol(s.c_str(), &end, 10);
    return *end == '\0';
}

} // namespace storage

// ---------------- hospital -> text ----------------
inline std::string serialize(const Hospital& h) {
    using namespace storage;
    std::ostringstream out;
    out << "SMARTTRIAGE|1\n";
    out << "META|" << h.arrivalCounter << "|" << h.clockTicks;
    for (int d = 0; d < DEPT_COUNT; d++) out << "|" << h.depts[d].doctors.getIndex();
    out << "\n";

    int n = h.table.getCount();
    Patient** all = new Patient*[n > 0 ? n : 1];
    h.table.collect(all);
    for (int i = 0; i < n; i++) {
        const Patient* p = all[i];
        int k = p->history.size();
        out << "P|" << clean(p->cnic) << "|" << clean(p->name) << "|" << p->age
            << "|" << clean(p->condition) << "|" << p->score << "|" << p->priority
            << "|" << p->arrivalNo << "|" << (p->waiting ? 1 : 0) << "|" << p->dept
            << "|" << p->lastAgedAt << "|" << k << "\n";
        Visit* visits = new Visit[k > 0 ? k : 1];
        p->history.toArray(visits);
        for (int j = 0; j < k; j++) {
            out << "V|" << clean(visits[j].date) << "|" << clean(visits[j].diagnosis)
                << "|" << visits[j].priority << "|" << clean(visits[j].doctor) << "\n";
        }
        delete[] visits;
    }
    delete[] all;

    for (int d = 0; d < DEPT_COUNT; d++) {
        const Department& dep = h.depts[d];
        int hs = dep.heap.getSize();
        Patient** hp = new Patient*[hs > 0 ? hs : 1];
        dep.heap.collect(hp);
        out << "HEAP|" << d;
        for (int i = 0; i < hs; i++) out << "|" << clean(hp[i]->cnic);
        out << "\n";
        delete[] hp;

        int qs = dep.queue.size();
        Patient** qp = new Patient*[qs > 0 ? qs : 1];
        dep.queue.collect(qp);
        out << "QUEUE|" << d;
        for (int i = 0; i < qs; i++) out << "|" << clean(qp[i]->cnic);
        out << "\n";
        delete[] qp;
    }
    out << "END\n";
    return out.str();
}

// ---------------- text -> hospital ----------------
// 'h' must be a FRESH (empty) Hospital. Returns false + err on any problem.
inline bool deserialize(Hospital& h, const std::string& text, std::string& err) {
    using namespace storage;
    std::istringstream in(text);
    std::string line;
    if (!std::getline(in, line) || line.compare(0, 13, "SMARTTRIAGE|1") != 0) {
        err = "this is not a Smart Triage save file";
        return false;
    }

    h.table.setAnnounceRehash(false);        // no [REHASH] messages while loading
    Patient* current = nullptr;
    int visitsLeft = 0;
    int waitingFlagged = 0, placed = 0;
    bool sawEnd = false;

    while (std::getline(in, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        if (line.empty()) continue;

        int n = 0;
        std::string* f = splitLine(line, n);
        std::string problem;
        const std::string& tag = f[0];

        if (tag == "META") {
            long a = 0, c = 0;
            if (n != 3 + DEPT_COUNT || !toLong(f[1], a) || !toLong(f[2], c)) problem = "bad META line";
            else {
                h.arrivalCounter = a;
                h.clockTicks = c;
                for (int d = 0; d < DEPT_COUNT && problem.empty(); d++) {
                    long idx = 0;
                    if (!toLong(f[3 + d], idx) || !h.depts[d].doctors.setIndex((int)idx))
                        problem = "bad doctor index";
                }
            }
        } else if (tag == "P") {
            long age, score, pri, arr, wait, dept, aged, visits;
            if (n != 12 || visitsLeft != 0 ||
                !toLong(f[3], age) || !toLong(f[5], score) || !toLong(f[6], pri) ||
                !toLong(f[7], arr) || !toLong(f[8], wait) || !toLong(f[9], dept) ||
                !toLong(f[10], aged) || !toLong(f[11], visits) ||
                pri < 1 || pri > 5 || dept < 0 || dept >= DEPT_COUNT ||
                (wait != 0 && wait != 1) || visits < 0 || f[1].empty()) {
                problem = "bad patient line";
            } else {
                Patient* p = new Patient(f[1], f[2], (int)age);
                p->condition = f[4];
                p->score = (int)score;
                p->priority = (int)pri;
                p->arrivalNo = arr;
                p->waiting = (wait == 1);
                p->dept = (int)dept;
                p->lastAgedAt = aged;
                if (!h.table.insert(p)) {
                    delete p;
                    problem = "duplicate CNIC " + f[1];
                } else {
                    current = p;
                    visitsLeft = (int)visits;
                    if (p->waiting) waitingFlagged++;
                }
            }
        } else if (tag == "V") {
            long pri;
            if (n != 5 || current == nullptr || visitsLeft <= 0 || !toLong(f[3], pri)) {
                problem = "bad visit line";
            } else {
                Visit v = { f[1], f[2], (int)pri, f[4] };
                current->history.push(v);
                visitsLeft--;
            }
        } else if (tag == "HEAP" || tag == "QUEUE") {
            long dept;
            if (n < 2 || !toLong(f[1], dept) || dept < 0 || dept >= DEPT_COUNT) {
                problem = "bad list line";
            } else {
                for (int i = 2; i < n && problem.empty(); i++) {
                    Patient* p = h.table.search(f[i]);
                    if (p == nullptr || !p->waiting || p->dept != (int)dept) {
                        problem = "waiting list refers to unknown patient " + f[i];
                    } else if (tag == "HEAP") {
                        if (p->heapIndex != -1) problem = "patient listed twice";
                        else { h.depts[dept].heap.insert(p); placed++; }
                    } else {
                        h.depts[dept].queue.enqueue(p);
                        placed++;
                    }
                }
            }
        } else if (tag == "END") {
            sawEnd = true;
        } else {
            problem = "unknown line type '" + tag + "'";
        }

        delete[] f;
        if (!problem.empty()) {
            err = problem;
            return false;
        }
    }

    if (!sawEnd) { err = "file is incomplete (END missing)"; return false; }
    if (visitsLeft != 0) { err = "file is incomplete (visit history cut off)"; return false; }
    if (placed != waitingFlagged) { err = "waiting lists do not match the patient records"; return false; }

    h.table.setAnnounceRehash(true);
    return true;
}

// ---------------- file helpers ----------------
inline bool saveToFile(const Hospital& h, const char* path) {
    std::ofstream f(path);
    if (!f) return false;
    f << serialize(h);
    return f.good();
}

inline LoadResult loadFromFile(Hospital& h, const char* path, std::string& err) {
    std::ifstream f(path);
    if (!f) return LOAD_NO_FILE;
    std::ostringstream buf;
    buf << f.rdbuf();
    return deserialize(h, buf.str(), err) ? LOAD_OK : LOAD_ERROR;
}
