<div align="center">

# 🏥 Smart Triage System

### City Hospital Rawalpindi - Data Structures & Algorithms PBL

A console-based emergency triage system written in **C++**, where every data structure
<<<<<<< HEAD
(Heap, Hash Table, Queue, Stack) is **built from scratch** — no STL containers.
It also comes with a **project website** (HTML / CSS / JavaScript) that shows the idea in the browser.
=======
(Heap, Hash Table, Queue, Stack) is **built from scratch** - no STL containers.
>>>>>>> 7fbc9b2c351d60dcee44d17271f9fc6bc5ebbb6f

![C++11](https://img.shields.io/badge/C++11-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![Data Structures](https://img.shields.io/badge/DATA_STRUCTURES-6C3BAA?style=for-the-badge)
![Algorithms](https://img.shields.io/badge/ALGORITHMS-0F766E?style=for-the-badge)
![Git](https://img.shields.io/badge/GIT-F05032?style=for-the-badge&logo=git&logoColor=white)
![GitHub](https://img.shields.io/badge/GITHUB-181717?style=for-the-badge&logo=github&logoColor=white)

[🌐 Live Demo](#-live-demo) · [✨ Features](#-features) · [📸 Screenshots](#-screenshots) · [🚀 Getting Started](#-getting-started) · [⏱️ Complexity](#️-time-complexity) · [👩‍💻 Authors](#-authors)

</div>

---

## 📖 About the Project

In a busy hospital emergency room, the sickest patient must be seen first, a patient's record must be found
instantly, and nobody should wait forever. This project solves that problem with **pure data structures**:

- Patients get a **priority from 1 (Critical) to 5 (Normal)** automatically from their symptoms.
- The doctor always sees the **most critical patient first**.
- Any patient is found **by CNIC / ID in O(1) average time** (well within the 1-second requirement).
- Every patient keeps a **visit history**, latest visit first.

On top of the four required tasks we added several advanced features (see [Features](#-features)).

---

## 🌐 Live Demo

<<<<<<< HEAD
🔗 **Project website:** [https://shehla-codex.github.io/smart-triage-system-dsa/](https://shehla-codex.github.io/smart-triage-system-dsa/)

The website (`index.html`) is a browser version of the project. It works on any device, with nothing to install.
See the [website screenshots](#-project-website) below.

> The real, complete project is the **C++ program** in this repository. The website is a visual demo of the same idea.
=======
 https://shehla-codex.github.io/smart-triage-system-dsa/
>>>>>>> 7fbc9b2c351d60dcee44d17271f9fc6bc5ebbb6f

---

## ✨ Features

### ✅ Core requirements

| Task | Data Structure | What it does |
|------|----------------|--------------|
| **1. Priority** | **Min-Heap** (priority queue) | Priority 1 (Critical) → 5 (Normal). The most critical patient always comes out first. Insert / delete are `O(log n)`. |
| **2. Fast search** | **Hash Table** + chaining | CNIC / ID is the key, the full patient record is the value. Own hash function, collisions handled by **chaining**, average search `O(1)`. |
| **3. Normal OPD line** | **Queue** (linked list, FIFO) | First come, first served for normal patients. Enqueue / dequeue `O(1)`. |
| **4. Patient history** | **Stack** (linked list, LIFO) | Previous visits are pushed on a stack, so the **last visit is shown first**. |

### 🚀 Advanced features

| Feature | Description |
|---------|-------------|
| 🧮 **Symptom Scoring Engine** | Symptoms are looked up in a second hash table, weights are added (plus an age bonus for children and elderly) and the score becomes the priority automatically. |
| 🔗 **Indexed Heap** | Every patient remembers his position in the heap, so after the hash table finds him in `O(1)`, his priority is updated or he is removed in `O(log n)` - no scanning. |
| ⏳ **Aging (anti-starvation)** | A patient who keeps waiting becomes one level more critical after every 3 served patients. Queue patients are promoted into the heap, so nobody waits forever. |
| ♻️ **Dynamic Rehashing + Statistics** | The hash table starts small and doubles (next prime) when the load factor passes 0.75. A statistics screen shows collisions, longest chain and rehash count. |
| 🏢 **Multi-Department system** | **Emergency, Cardiology, General** — each with its own heap, OPD queue and doctors. The department is chosen from the most severe symptom; priority 1 always goes to Emergency. |
| 👨‍⚕️ **Doctor roster** | Doctors of each department sit in a **circular queue**, so patients are shared fairly (round-robin). Every visit records which doctor treated the patient. |
| 🎯 **Auto call mode** | One option finds the most critical patient across **all** departments. |
| ↩️ **Undo (stack of snapshots)** | The last 20 actions (check-in, call next, priority change, load) can be undone — aging, doctor rotation and history are restored correctly. |
| 💾 **Save / Load** | Data is saved to `triage_data.txt` on exit and loaded automatically on start-up. Damaged files are detected and never crash the program. |
| 📊 **Benchmark mode** | Generates random patients, measures every operation and checks correctness, proving the 1-second search requirement with real numbers. |
| 🌐 **Project website** | A browser version with a dashboard and a live waiting queue, hosted on GitHub Pages. |

---

## 🔄 How It Works

```mermaid
flowchart TD
    A["Patient arrives"] --> B{"CNIC in Hash Table?"}
    B -->|"New"| C["Create patient record"]
    B -->|"Returning"| D["Load record and history"]
    C --> E["Enter symptoms"]
    D --> E
    E --> F["Scoring engine gives score, priority 1-5 and department"]
    F --> G{"Priority 1 to 3?"}
    G -->|"Yes"| H["Department Min-Heap (URGENT)"]
    G -->|"No"| I["Department FIFO Queue (OPD)"]
    H --> J["Doctor calls next patient"]
    I --> J
    J --> K["Visit pushed on the patient's history Stack"]
    K --> L["Aging for everyone still waiting"]
```

### Symptom score → priority

| Score | Priority |
|-------|----------|
| any symptom with weight 10, **or** score ≥ 12 | **1** — Critical (always Emergency) |
| 8 – 11 | **2** |
| 5 – 7 | **3** |
| 3 – 4 | **4** |
| 0 – 2 | **5** — Normal |

Priorities **1–3** go to the department's **heap**, priorities **4–5** go to its **OPD queue**.
Children (≤ 5 years) and elderly (≥ 65 years) get **+2** score.

<details>
<summary><b>📋 All known symptoms (weight and department)</b></summary>

| Symptom | Weight | Department |
|---------|:------:|------------|
| unconscious | 10 | Emergency |
| not breathing | 10 | Emergency |
| cardiac arrest | 10 | Emergency |
| severe bleeding | 10 | Emergency |
| stroke symptoms | 10 | Emergency |
| chest pain | 8 | Cardiology |
| difficulty breathing | 8 | Cardiology |
| seizure | 8 | Emergency |
| head injury | 6 | Emergency |
| fracture | 5 | Emergency |
| deep wound | 5 | Emergency |
| severe abdominal pain | 5 | Emergency |
| high fever | 3 | General |
| vomiting | 2 | General |
| dizziness | 2 | Cardiology |
| sprain | 2 | General |
| headache | 1 | General |
| cough | 1 | General |
| sore throat | 1 | General |
| cold | 1 | General |
| rash | 1 | General |
| body ache | 1 | General |
| mild fever | 1 | General |
| checkup | 0 | General |

</details>

---

## 📸 Screenshots

### 💻 C++ console program

#### Main menu
<img src="screenshots/01-main-menu.png" alt="Main menu" width="700">

#### Symptom scoring and automatic priority
<img src="screenshots/02-checkin-scoring.png" alt="Check-in with symptom scoring" width="700">

#### Waiting lists of all three departments
<img src="screenshots/03-waiting-lists.png" alt="Waiting lists" width="700">

#### Doctor calls the most critical patient (Auto mode)
<img src="screenshots/04-doctor-auto-call.png" alt="Doctor auto call" width="700">

#### Aging in action
<img src="screenshots/05-aging.png" alt="Aging" width="700">

#### Indexed heap: update a patient's priority
<img src="screenshots/06-priority-update.png" alt="Priority update" width="700">

#### Undo last action
<img src="screenshots/07-undo.png" alt="Undo" width="700">

#### Save and load
<img src="screenshots/08-save-load.png" alt="Save and load" width="700">

#### Rehashing and hash table statistics
<img src="screenshots/09-hash-stats-rehash.png" alt="Rehash and hash statistics" width="700">

#### Benchmark mode
<img src="screenshots/10-benchmark.png" alt="Benchmark" width="700">

### 🌐 Project website

#### Dashboard
<img src="screenshots/11-web-dashboard.png" alt="Website dashboard" width="700">

#### Patient queue
<img src="screenshots/12-web-queue.png" alt="Website patient queue" width="700">

---

## 🛠️ Tech Stack

**Core project**

![C++11](https://img.shields.io/badge/C++11-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![Data Structures](https://img.shields.io/badge/DATA_STRUCTURES-6C3BAA?style=for-the-badge)
![Algorithms](https://img.shields.io/badge/ALGORITHMS-0F766E?style=for-the-badge)
![g++](https://img.shields.io/badge/G++-MINGW--W64-0078D6?style=for-the-badge)

**Tools**

![Git](https://img.shields.io/badge/GIT-F05032?style=for-the-badge&logo=git&logoColor=white)
![GitHub](https://img.shields.io/badge/GITHUB-181717?style=for-the-badge&logo=github&logoColor=white)
![GitHub Pages](https://img.shields.io/badge/GITHUB_PAGES-222222?style=for-the-badge&logo=githubpages&logoColor=white)

**Project website**

![HTML5](https://img.shields.io/badge/HTML5-E34F26?style=for-the-badge&logo=html5&logoColor=white)
![CSS3](https://img.shields.io/badge/CSS3-1572B6?style=for-the-badge&logo=css3&logoColor=white)
![JavaScript](https://img.shields.io/badge/JAVASCRIPT-F7DF1E?style=for-the-badge&logo=javascript&logoColor=black)

> The C++ program uses only `std::string` and the standard input/output, file, time and random libraries.
> **No** `vector`, `map`, `unordered_map`, `stack`, `queue` or `priority_queue`.

---

## 🧱 Why These Data Structures?

| Need | Structure | Why this one |
|------|-----------|--------------|
| Always serve the most critical patient | **Min-Heap** | The smallest priority number is at the root, so the next patient is found in `O(1)` and insert / delete need only `O(log n)`. A sorted list would need `O(n)` per insert. |
| Find a patient instantly by CNIC | **Hash Table** | Jumps straight to one bucket, so search is `O(1)` on average. A list or array would need `O(n)`. |
| Fair line for normal patients | **Queue** | FIFO is exactly "first come, first served" with `O(1)` at both ends. |
| Show the latest visit first | **Stack** | LIFO puts the newest visit on top; push and pop are `O(1)`. |
| Change priority of a waiting patient quickly | **Indexed Heap** | Remembering each patient's heap position avoids an `O(n)` search. |
| Rotate doctors fairly | **Circular Queue** | The index wraps around, so `callNext` is `O(1)`. |
| Undo the last actions | **Bounded Stack of snapshots** | The newest snapshot is on top; the oldest of 20 is dropped automatically. |

---

## ⏱️ Time Complexity

| Operation | Structure | Time |
|-----------|-----------|------|
| Insert patient | Min-Heap | `O(log n)` |
| Extract most critical patient | Min-Heap | `O(log n)` |
| See next patient (peek) | Min-Heap | `O(1)` |
| Update priority by index | Indexed Heap | `O(log n)` |
| Remove any patient | Indexed Heap | `O(log n)` |
| Aging pass over a heap | Min-Heap | `O(n)` |
| Insert patient record | Hash Table | `O(1)` average, amortized with rehashing |
| Search by CNIC | Hash Table | `O(1)` average, `O(n)` worst case |
| Rehash (occasional) | Hash Table | `O(n)` |
| Look up a symptom | Symptom Hash Table | `O(1)` average |
| Enqueue / dequeue | OPD Queue | `O(1)` |
| Remove from the middle | OPD Queue | `O(n)` |
| Push / pop / peek visit | Stack | `O(1)` |
| Next doctor | Circular Queue | `O(1)` |
| Undo snapshot push / pop | Bounded Stack | `O(S)`, S = size of the saved state |
| Save / load | Text file | `O(n + visits)` |

**Why heap insert and delete are `O(log n)`:** the heap is a complete binary tree of height `⌊log₂ n⌋`.
Insert sifts the new node up one path, delete sifts the moved node down one path, and every step costs `O(1)`.

**Why hash search is `O(1)` on average:** the hash function leads straight to one bucket. Rehashing keeps the load
factor at or below 0.75, so every chain stays short and the work per search is constant.

---

## 📁 Project Structure

```
smart-triage-system-dsa/
├── main.cpp          # menu and program flow
├── Hospital.h        # departments, doctors, aging, routing
├── Patient.h         # patient record + department constants
├── MinHeap.h         # Task 1: indexed min-heap (priority queue)
├── HashTable.h       # Task 2: hash table, chaining, rehashing, statistics
├── Queue.h           # Task 3: FIFO OPD queue
├── Stack.h           # Task 4: visit history stack
├── SymptomTable.h    # symptom scoring engine (hash table)
├── DoctorRoster.h    # circular queue of doctors
├── UndoStack.h       # undo (bounded stack of snapshots)
├── Storage.h         # save / load to text file
├── Benchmark.h       # benchmark mode
├── index.html        # project website (GitHub Pages)
├── .gitignore        # files Git should ignore
├── README.md         # this file
└── screenshots/      # images used in this README
```

---

## 🚀 Getting Started

### Requirements
- A C++ compiler with C++11 support (`g++`; on Windows use **MinGW-w64**).

### Build and run

```bash
git clone https://github.com/shehla-codex/smart-triage-system-dsa.git
cd smart-triage-system-dsa
g++ -std=c++11 -o triage main.cpp
```

| System | Run |
|--------|-----|
| Windows | `triage.exe` |
| Linux / macOS | `./triage` |

### Menu

```
  1. Patient check-in
  2. Doctor: call next patient
  3. Search patient by CNIC / ID
  4. View patient history
  5. Show waiting lists (all departments)
  6. Update patient priority (condition changed)
  7. Hash table statistics
  8. Benchmark mode
  9. Undo last action
 10. Save data to file
 11. Load data from file
  0. Save & Exit
```

### Quick demo

Choose `1` and check in these patients (CNIC, name, age, symptoms):

| CNIC | Name | Age | Symptoms | Result |
|------|------|-----|----------|--------|
| 1001 | Ali | 55 | `chest pain, dizziness` | Priority 2 → **Cardiology** heap |
| 1002 | Sara | 30 | `fracture` | Priority 3 → **Emergency** heap |
| 1003 | Hina | 28 | `unconscious` | Priority 1 → **Emergency** heap |
| 1004 | Omar | 40 | `cold` | Priority 5 → **General** OPD queue |

Then choose `5` to see the waiting lists and `2` → `4` (Auto) to let a doctor see the most critical patient first.

### Open the website locally

No build needed: just double-click `index.html`, or visit the [live demo](#-live-demo).

---

## 📊 Benchmark

Menu option `8` runs on separate random data, so your hospital records are never touched.
It measures every operation and checks that the heap serves patients in priority order, the queue serves in FIFO order
and every patient can be found. Example run with **500 patients** (numbers depend on the computer):

```
Hash search found all patients : PASS (500/500)
Heap served in priority order  : PASS
Queue served in FIFO order     : PASS
Slowest single hash search     : 4.100 us  (limit = 1,000,000 us)  -> PASS
Hash search is about 12x faster than linear search at n = 500

Table size 797 | Load factor 0.63 | Collisions 125 | Longest chain 4 | Rehash count 6
```

---

## 💾 Save File

Data is stored in a readable text file, `triage_data.txt`, in the folder of the program:
patients, their visit history, the waiting lists, the doctor rotation and the clock used for aging.
It is loaded automatically at start-up and saved when you choose `0` (Save & Exit) or `10`.
Delete the file to start with an empty hospital.

---

## 👩‍💻 Authors

| Name | Registration No. |
|------|------------------|
| **Shehla Bibi** | F25608069 |
| **Manhal Fida** | F25608057 |

**Course:** Data Structures & Algorithms — Project Based Learning (PBL)
**Instructor:** Javeria Munir
**University:** NUTECH Islamabad

---

<div align="center">

⭐ _An academic project built to learn Heaps, Hash Tables, Queues and Stacks the hard way — from scratch._ ⭐

</div>
