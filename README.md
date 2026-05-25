<p align="center">
  <h1 align="center">🧠 Cognitive Task Scheduler v2.0</h1>
  <p align="center">
    <strong>An intelligent task scheduling engine powered by Greedy and Dynamic Programming algorithms</strong>
  </p>
  <p align="center">
    <img src="https://img.shields.io/badge/Language-C%2B%2B17-blue?style=for-the-badge&logo=cplusplus" alt="C++17">
    <img src="https://img.shields.io/badge/Algorithms-Greedy%20%7C%20DP-green?style=for-the-badge" alt="Algorithms">
    <img src="https://img.shields.io/badge/License-MIT-yellow?style=for-the-badge" alt="License">
  </p>
</p>

---

## 📖 Overview

**Cognitive Task Scheduler** is a console-based C++ application that helps users optimally schedule their daily activities under **mental energy** and **time** constraints. It models the real-world problem of cognitive fatigue — where different types of tasks drain varying amounts of mental energy — and finds the best combination of tasks to maximize total priority.

The scheduler implements and **compares two algorithmic strategies** side by side:

| Algorithm | Approach | Guarantee |
|-----------|----------|-----------|
| **Greedy** | Sorts tasks by priority-to-mental-load ratio, picks top-fitting tasks | Fast heuristic — may miss the global optimum |
| **Dynamic Programming** | 2D 0/1 Knapsack over energy × time dimensions | Guarantees the **globally optimal** solution |

---

## ✨ Features

- **Dual-Constraint Optimization** — Schedules tasks subject to both mental energy *and* time budgets (2D Knapsack).
- **Algorithm Comparison** — Runs Greedy and DP side by side with a detailed comparison table.
- **Mental Load Model** — Automatically assigns cognitive costs based on activity category:
  | Category | Mental Load |
  |----------|:-----------:|
  | Physical | 5 |
  | Study | 4 |
  | Travel | 3 |
  | Other | 2 |
- **Persistent Storage** — Save and load task lists to/from `tasks.txt` (CSV format).
- **Input Validation** — Robust error handling for all user inputs with range checks.
- **Sample Data** — Built-in dataset of 7 tasks for quick demonstration.
- **Efficiency Scoring** — Custom metric to evaluate how effectively resources are utilized.

---

## 🏗️ Architecture

```
┌──────────────────────────────────────────────────────┐
│                   UserInterface                      │
│   (Menu system, I/O handling, display formatting)    │
└──────────┬───────────────────────────────┬───────────┘
           │                               │
           ▼                               ▼
┌─────────────────────┐       ┌─────────────────────────┐
│   GreedyScheduler   │       │     DPScheduler         │
│  (Ratio-based sort  │       │  (2D 0/1 Knapsack with  │
│   + greedy pick)    │       │   backtracking)         │
└─────────┬───────────┘       └────────────┬────────────┘
          │                                │
          └──────────┬─────────────────────┘
                     ▼
          ┌─────────────────────┐
          │  Scheduler (Base)   │
          │  (Abstract class)   │
          └─────────────────────┘
                     ▲
                     │
          ┌─────────────────────┐
          │     Activity        │       ┌──────────────────┐
          │  (Task data model)  │◄──────│  ScheduleResult  │
          └─────────────────────┘       │  (Output stats)  │
                                        └──────────────────┘
```

### Class Descriptions

| Class | Responsibility |
|-------|---------------|
| `Activity` | Data model for a single task — stores name, category, duration, priority, and computed mental load. Handles CSV serialization/deserialization. |
| `Scheduler` | Abstract base class defining the scheduling interface. Holds the task list and capacity constraints. |
| `GreedyScheduler` | Implements the greedy heuristic: sorts by `priority / mentalLoad` ratio, then picks tasks that fit. |
| `DPScheduler` | Implements the 2D 0/1 Knapsack via bottom-up dynamic programming with backtracking to recover the selected tasks. |
| `ScheduleResult` | Struct that encapsulates the output of any scheduling algorithm — selected tasks, aggregate stats, and efficiency score. |
| `UserInterface` | Manages the interactive console menu, input validation, file I/O, and result display. |

---

## 🔧 Build & Run

### Prerequisites

- A C++17 compatible compiler (`g++`, `clang++`, or MSVC)
- No external libraries required — uses only the C++ Standard Library

### Compilation

**Using g++ (Linux / macOS / MinGW)**
```bash
g++ -std=c++17 -O2 -o scheduler main.cpp
```

**Using clang++**
```bash
clang++ -std=c++17 -O2 -o scheduler main.cpp
```

**Using MSVC (Windows — Developer Command Prompt)**
```cmd
cl /EHsc /std:c++17 /O2 main.cpp /Fe:scheduler.exe
```

### Running

```bash
./scheduler          # Linux / macOS
scheduler.exe        # Windows
```

---

## 🚀 Usage Guide

### Main Menu

```
============================================================
        COGNITIVE TASK SCHEDULER  v2.0
     Greedy + Dynamic Programming Engine
============================================================

------------------------------------------------------------
  1. Add Activity
  2. View All Activities
  3. Remove Activity
  4. Set Capacity (Energy & Time)
  5. Run Scheduler (Greedy + DP)
  6. Save Tasks to File
  7. Load Tasks from File
  8. Load Sample Data
  9. Exit
------------------------------------------------------------
  Choice:
```

### Quick Start (Demo)

1. Select **Option 8** → Loads 7 sample tasks with preset capacity (Energy: 10, Time: 8h)
2. Select **Option 2** → View all loaded activities
3. Select **Option 5** → Run both schedulers and see the comparison

### Typical Workflow

1. **Add Activities** (Option 1) — Enter task name, category, duration, and priority
2. **Set Capacity** (Option 4) — Define your mental energy budget (1–100) and available hours (1–24)
3. **Run Scheduler** (Option 5) — Compare Greedy vs. DP results
4. **Save** (Option 6) — Persist your task list to `tasks.txt` for later use

---

## 📊 Algorithm Details

### Greedy Algorithm

```
1. Compute efficiency ratio for each task:  ratio = priority / mentalLoad
2. Sort tasks by ratio in descending order
3. Iterate through sorted list:
     If task fits within remaining energy AND time → select it
4. Return selected tasks
```

- **Time Complexity:** O(n log n) — dominated by sorting
- **Space Complexity:** O(n)
- **Optimality:** Not guaranteed — may miss combinations where lower-ratio tasks yield better overall results

### Dynamic Programming (2D 0/1 Knapsack)

```
1. Build 3D table: dp[i][e][t] = max priority using first i tasks
   with at most e energy and t time
2. For each task i, energy level e, time level t:
     dp[i][e][t] = max(
       dp[i-1][e][t],                                          // skip task
       dp[i-1][e - load_i][t - dur_i] + priority_i             // take task
     )
3. Backtrack from dp[n][E][T] to recover selected tasks
```

- **Time Complexity:** O(n × E × T) — where E = energy capacity, T = time capacity
- **Space Complexity:** O(n × E × T)
- **Optimality:** ✅ Guaranteed globally optimal solution

### Efficiency Score

The efficiency score quantifies how effectively the algorithm utilizes available resources:

```
efficiency = (totalPriority / (max(energyUsed, timeUsed) + 1)) × 10
```

Capped at 100.0 for normalization.

---

## 💾 File Format

Tasks are persisted in `tasks.txt` using a simple CSV format:

```
<energyCap>,<timeCap>
<name>,<category>,<duration>,<priority>
<name>,<category>,<duration>,<priority>
...
```

**Example:**
```
10,8
Algorithms Study,Study,4,8
Morning Gym,Physical,1,6
City Day Trip,Travel,3,5
Reply Emails,Other,1,4
ML Online Course,Study,2,9
```

---

## 🧪 Sample Output

```
============================================================
  ALGORITHM COMPARISON
------------------------------------------------------------
  Metric                Greedy         DP (Optimal)
------------------------------------------------------------
  Total Priority        27             30
  Energy Used           9              10
  Time Used (h)         7              8
  Tasks Selected        4              5
  Efficiency Score      33.8           33.3
------------------------------------------------------------
  ★ DP found a BETTER solution by +3 priority points.
============================================================
```

---

## 🗂️ Project Structure

```
cognitive-task-scheduler/
├── main.cpp          # Complete source code (single-file architecture)
├── tasks.txt         # Auto-generated task persistence file
└── README.md         # This file
```

---

## 🤝 Contributing

1. **Fork** the repository
2. **Create** a feature branch (`git checkout -b feature/my-feature`)
3. **Commit** your changes (`git commit -m 'Add new feature'`)
4. **Push** to the branch (`git push origin feature/my-feature`)
5. **Open** a Pull Request

---

## 📜 License

This project is licensed under the **MIT License** — see the [LICENSE](LICENSE) file for details.

---

## 🙏 Acknowledgments

- Inspired by cognitive load theory and the **0/1 Knapsack Problem**
- Built as a demonstration of **algorithm design and comparison** in C++
- Uses polymorphism and the **Strategy Pattern** for extensible scheduler architecture

---

<p align="center">
  <em>Plan smart, think less, achieve more. 🚀</em>
</p>
