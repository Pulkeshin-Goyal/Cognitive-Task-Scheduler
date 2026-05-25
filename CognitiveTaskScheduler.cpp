#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <limits>
#include <stdexcept>

using namespace std;


const string SAVE_FILE = "tasks.txt";   

class Activity {
public:
    string name;
    string category;   
    int    duration;
    int    priority;
    int    mentalLoad; 

    // ── Constructor ─────────────────────────────────────────
    Activity(const string& n, const string& cat, int dur, int pri)
        : name(n), category(cat), duration(dur), priority(pri)
    {
        mentalLoad = computeMentalLoad(cat);
    }

    static int computeMentalLoad(const string& cat) {
        if (cat == "Study")    return 4;
        if (cat == "Travel")   return 3;
        if (cat == "Physical") return 5;
        return 2; // "Other"
    }

    // ── Efficiency ratio used by the Greedy algorithm ───────
    double efficiencyRatio() const {
        if (mentalLoad == 0) return 0.0;
        return static_cast<double>(priority) / mentalLoad;
    }

    // ── Pretty-print one activity row ───────────────────────
    void print(int index = -1) const {
        if (index >= 0)
            cout << "  [" << index << "] ";
        else
            cout << "      ";
        cout << left  << setw(20) << name
             << setw(10) << category
             << "Duration: " << setw(3) << duration << "h  "
             << "Priority: " << setw(3) << priority << "  "
             << "MentalLoad: " << mentalLoad << "\n";
    }

    // ── Serialise to CSV line ────────────────────────────────
    string toCSV() const {
        return name + "," + category + "," +
               to_string(duration) + "," + to_string(priority);
    }

    // ── Deserialise from CSV line ────────────────────────────
    static Activity fromCSV(const string& line) {
        istringstream ss(line);
        string n, cat, durStr, priStr;
        getline(ss, n,      ',');
        getline(ss, cat,    ',');
        getline(ss, durStr, ',');
        getline(ss, priStr, ',');
        return Activity(n, cat, stoi(durStr), stoi(priStr));
    }
};

// ============================================================
//  STRUCT: ScheduleResult
//  Holds the output of a scheduling algorithm for comparison.
// ============================================================
struct ScheduleResult {
    string              algorithmName;
    vector<Activity>    selected;
    int                 totalPriority  = 0;
    int                 energyUsed     = 0;
    int                 timeUsed       = 0;
    double              efficiency     = 0.0; // % of capacity used meaningfully

    void computeStats(int energyCap, int timeCap) {
        totalPriority = 0;
        energyUsed    = 0;
        timeUsed      = 0;
        for (const auto& a : selected) {
            totalPriority += a.priority;
            energyUsed    += a.mentalLoad;
            timeUsed      += a.duration;
        }
        // Efficiency = priority gained per unit of resource consumed
        double maxResource = max(energyCap, timeCap);
        double usedResource = max(energyUsed, timeUsed);
        efficiency = (maxResource > 0)
            ? (static_cast<double>(totalPriority) / (usedResource + 1)) * 10.0
            : 0.0;
        if (efficiency > 100.0) efficiency = 100.0;
    }
};

// ============================================================
//  CLASS: Scheduler (Abstract Base)
//  All scheduling strategies inherit from this.
// ============================================================
class Scheduler {
protected:
    vector<Activity> activities;
    int energyCap;  // Max mental energy
    int timeCap;    // Max time (hours)

public:
    Scheduler(const vector<Activity>& acts, int eCap, int tCap)
        : activities(acts), energyCap(eCap), timeCap(tCap) {}

    virtual ~Scheduler() = default;

    // Pure virtual — subclasses must implement
    virtual ScheduleResult schedule() = 0;
};

// ============================================================
//  CLASS: GreedyScheduler
//  Sorts tasks by priority/mentalLoad ratio and picks greedily.
// ============================================================
class GreedyScheduler : public Scheduler {
public:
    GreedyScheduler(const vector<Activity>& acts, int eCap, int tCap)
        : Scheduler(acts, eCap, tCap) {}

    ScheduleResult schedule() override {
        // Step 1: Sort by efficiency ratio (descending)
        vector<Activity> sorted = activities;
        sort(sorted.begin(), sorted.end(),
             [](const Activity& a, const Activity& b) {
                 return a.efficiencyRatio() > b.efficiencyRatio();
             });

        // Step 2: Greedily add tasks that fit within constraints
        ScheduleResult result;
        result.algorithmName = "Greedy";
        int energyLeft = energyCap;
        int timeLeft   = timeCap;

        for (const auto& act : sorted) {
            if (act.mentalLoad <= energyLeft && act.duration <= timeLeft) {
                result.selected.push_back(act);
                energyLeft -= act.mentalLoad;
                timeLeft   -= act.duration;
            }
        }

        result.computeStats(energyCap, timeCap);
        return result;
    }
};

// ============================================================
//  CLASS: DPScheduler
//  2D 0/1 Knapsack — guarantees the globally optimal solution.
// ============================================================
class DPScheduler : public Scheduler {
public:
    DPScheduler(const vector<Activity>& acts, int eCap, int tCap)
        : Scheduler(acts, eCap, tCap) {}

    ScheduleResult schedule() override {
        int n = static_cast<int>(activities.size());
        int E = energyCap;
        int T = timeCap;

        // dp[i][e][t] = max priority achievable using first i
        // activities with at most e energy and t time.
        // We use (n+1) × (E+1) × (T+1) table.
        vector<vector<vector<int>>> dp(
            n + 1,
            vector<vector<int>>(E + 1, vector<int>(T + 1, 0))
        );

        // Fill the DP table bottom-up
        for (int i = 1; i <= n; ++i) {
            const Activity& act = activities[i - 1];
            for (int e = 0; e <= E; ++e) {
                for (int t = 0; t <= T; ++t) {
                    // Option A: Skip this activity
                    dp[i][e][t] = dp[i - 1][e][t];

                    // Option B: Include this activity (if it fits)
                    if (act.mentalLoad <= e && act.duration <= t) {
                        int withItem = dp[i - 1][e - act.mentalLoad][t - act.duration]
                                       + act.priority;
                        dp[i][e][t] = max(dp[i][e][t], withItem);
                    }
                }
            }
        }

        // Backtrack to find which activities were selected
        ScheduleResult result;
        result.algorithmName = "Dynamic Programming";
        int e = E, t = T;
        for (int i = n; i >= 1; --i) {
            if (dp[i][e][t] != dp[i - 1][e][t]) {
                result.selected.push_back(activities[i - 1]);
                e -= activities[i - 1].mentalLoad;
                t -= activities[i - 1].duration;
            }
        }
        // Reverse to restore original order
        reverse(result.selected.begin(), result.selected.end());

        result.computeStats(energyCap, timeCap);
        return result;
    }
};

// ============================================================
//  CLASS: UserInterface
//  Handles all console I/O, menus, validation, and display.
// ============================================================
class UserInterface {
private:
    vector<Activity> activities; // Master task list
    int energyCap = 0;
    int timeCap   = 0;

    // ── Helper: read a validated integer in [lo, hi] ────────
    int readInt(const string& prompt, int lo, int hi) {
        int val;
        while (true) {
            cout << prompt;
            if (cin >> val && val >= lo && val <= hi) {
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                return val;
            }
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "  ✗ Invalid input. Enter a number between "
                 << lo << " and " << hi << ".\n";
        }
    }

    // ── Helper: read a non-empty trimmed string ──────────────
    string readString(const string& prompt) {
        string s;
        while (true) {
            cout << prompt;
            getline(cin, s);
            // Trim leading/trailing spaces
            size_t start = s.find_first_not_of(" \t");
            size_t end   = s.find_last_not_of(" \t");
            if (start != string::npos) {
                s = s.substr(start, end - start + 1);
                return s;
            }
            cout << "  ✗ Name cannot be empty.\n";
        }
    }

    // ── Helper: read a valid category ───────────────────────
    string readCategory() {
        cout << "  Category (1=Study  2=Travel  3=Physical  4=Other): ";
        int choice;
        while (!(cin >> choice) || choice < 1 || choice > 4) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "  ✗ Enter 1, 2, 3, or 4: ";
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        switch (choice) {
            case 1: return "Study";
            case 2: return "Travel";
            case 3: return "Physical";
            default: return "Other";
        }
    }

    // ── Display a separator line ─────────────────────────────
    void separator(bool bold = false, int width = 60) const {
        cout << string(width, bold ? '=' : '-') << "\n";
    }

    // ── Print a ScheduleResult block ─────────────────────────
    void printResult(const ScheduleResult& r, int eCap, int tCap) const {
        separator();
        cout << "  Algorithm  : " << r.algorithmName << "\n";
        cout << "  Tasks selected (" << r.selected.size() << "):\n";
        if (r.selected.empty()) {
            cout << "    (none — constraints too tight)\n";
        } else {
            for (const auto& a : r.selected) a.print();
        }
        cout << "\n";
        cout << "  ┌─ Statistics ──────────────────────────────┐\n";
        cout << "  │  Total Priority  : " << left << setw(24) << r.totalPriority << "│\n";
        cout << "  │  Energy Used     : " << setw(3) << r.energyUsed
             << " / " << setw(19) << eCap << "│\n";
        cout << "  │  Time Used       : " << setw(3) << r.timeUsed
             << "h / " << setw(17) << (to_string(tCap) + "h") << "│\n";
        cout << "  │  Efficiency Score: " << fixed << setprecision(1)
             << setw(23) << r.efficiency << "│\n";
        cout << "  └───────────────────────────────────────────┘\n";
    }

    // ── Run both algorithms and show comparison ──────────────
    void runSchedulers() {
        if (activities.empty()) {
            cout << "\n  ✗ No activities loaded. Add or load tasks first.\n";
            return;
        }
        if (energyCap == 0 || timeCap == 0) {
            cout << "\n  ✗ Please set capacity limits first (Option 4).\n";
            return;
        }

        cout << "\n";
        separator(true);
        cout << "  COGNITIVE TASK SCHEDULER — Results\n";
        separator(true);

        // Run Greedy
        GreedyScheduler gs(activities, energyCap, timeCap);
        ScheduleResult  greedyResult = gs.schedule();

        // Run DP
        DPScheduler    ds(activities, energyCap, timeCap);
        ScheduleResult dpResult = ds.schedule();

        printResult(greedyResult, energyCap, timeCap);
        cout << "\n";
        printResult(dpResult, energyCap, timeCap);

        // ── Comparison Summary ───────────────────────────────
        cout << "\n";
        separator(true);
        cout << "  ALGORITHM COMPARISON\n";
        separator();
        cout << "  " << left << setw(22) << "Metric"
             << setw(15) << "Greedy"
             << setw(15) << "DP (Optimal)" << "\n";
        separator();
        cout << "  " << setw(22) << "Total Priority"
             << setw(15) << greedyResult.totalPriority
             << setw(15) << dpResult.totalPriority << "\n";
        cout << "  " << setw(22) << "Energy Used"
             << setw(15) << greedyResult.energyUsed
             << setw(15) << dpResult.energyUsed << "\n";
        cout << "  " << setw(22) << "Time Used (h)"
             << setw(15) << greedyResult.timeUsed
             << setw(15) << dpResult.timeUsed << "\n";
        cout << "  " << setw(22) << "Tasks Selected"
             << setw(15) << greedyResult.selected.size()
             << setw(15) << dpResult.selected.size() << "\n";
        cout << "  " << setw(22) << "Efficiency Score"
             << setw(15) << fixed << setprecision(1) << greedyResult.efficiency
             << setw(15) << dpResult.efficiency << "\n";
        separator();

        int diff = dpResult.totalPriority - greedyResult.totalPriority;
        if (diff > 0)
            cout << "  ★ DP found a BETTER solution by +" << diff << " priority points.\n";
        else if (diff == 0)
            cout << "  ✓ Both algorithms reached the SAME optimal priority.\n";
        else
            cout << "  (Unexpected — DP should never be worse than Greedy.)\n";

        separator(true);
    }

    // ── Add a single activity interactively ─────────────────
    void addActivity() {
        cout << "\n  ── Add New Activity ──\n";
        string name = readString("  Activity Name      : ");
        string cat  = readCategory();
        int dur     = readInt("  Duration (1–24 hrs): ", 1, 24);
        int pri     = readInt("  Priority   (1–10)  : ", 1, 10);

        activities.emplace_back(name, cat, dur, pri);
        cout << "  ✓ Activity '" << name << "' added.\n";
    }

    // ── List all loaded activities ───────────────────────────
    void listActivities() const {
        if (activities.empty()) {
            cout << "\n  (No activities yet.)\n";
            return;
        }
        cout << "\n";
        separator();
        cout << "  " << left << setw(4) << "#"
             << setw(20) << "Name"
             << setw(10) << "Category"
             << setw(10) << "Duration"
             << setw(10) << "Priority"
             << "MentalLoad\n";
        separator();
        for (int i = 0; i < (int)activities.size(); ++i) {
            const auto& a = activities[i];
            cout << "  " << setw(4) << (i + 1)
                 << setw(20) << a.name
                 << setw(10) << a.category
                 << setw(7)  << a.duration << "h  "
                 << setw(10) << a.priority
                 << a.mentalLoad << "\n";
        }
        separator();
        cout << "  Total activities: " << activities.size() << "\n";
    }

    // ── Remove an activity by index ──────────────────────────
    void removeActivity() {
        listActivities();
        if (activities.empty()) return;
        int idx = readInt("  Enter # to remove (0 to cancel): ",
                          0, static_cast<int>(activities.size()));
        if (idx == 0) return;
        cout << "  ✓ Removed '" << activities[idx - 1].name << "'.\n";
        activities.erase(activities.begin() + idx - 1);
    }

    // ── Set energy and time capacity ─────────────────────────
    void setCapacity() {
        cout << "\n  ── Set Capacity Limits ──\n";
        energyCap = readInt("  Max Mental Energy (1–100): ", 1, 100);
        timeCap   = readInt("  Max Time in hours (1–24) : ", 1, 24);
        cout << "  ✓ Capacity set — Energy: " << energyCap
             << "  Time: " << timeCap << "h\n";
    }

    // ── Save tasks to file ───────────────────────────────────
    void saveTasks() const {
        ofstream file(SAVE_FILE);
        if (!file.is_open()) {
            cout << "  ✗ Could not open '" << SAVE_FILE << "' for writing.\n";
            return;
        }
        // First line: capacities
        file << energyCap << "," << timeCap << "\n";
        for (const auto& a : activities)
            file << a.toCSV() << "\n";
        cout << "  ✓ " << activities.size()
             << " task(s) saved to '" << SAVE_FILE << "'.\n";
    }

    // ── Load tasks from file ─────────────────────────────────
    void loadTasks() {
        ifstream file(SAVE_FILE);
        if (!file.is_open()) {
            cout << "  ✗ File '" << SAVE_FILE << "' not found.\n";
            return;
        }
        activities.clear();
        string line;
        bool firstLine = true;
        int loaded = 0;

        while (getline(file, line)) {
            if (line.empty()) continue;
            if (firstLine) {
                // Parse capacity line
                istringstream ss(line);
                string eStr, tStr;
                getline(ss, eStr, ',');
                getline(ss, tStr, ',');
                try {
                    energyCap = stoi(eStr);
                    timeCap   = stoi(tStr);
                } catch (...) {
                    cout << "  ✗ Corrupt capacity line — defaults kept.\n";
                }
                firstLine = false;
                continue;
            }
            try {
                activities.push_back(Activity::fromCSV(line));
                ++loaded;
            } catch (...) {
                cout << "  ✗ Skipping malformed line: " << line << "\n";
            }
        }
        cout << "  ✓ Loaded " << loaded << " task(s) from '"
             << SAVE_FILE << "'. "
             << "Capacity — Energy: " << energyCap
             << "  Time: " << timeCap << "h\n";
    }

    // ── Load built-in sample data for quick demo ─────────────
    void loadSampleData() {
        activities.clear();
        activities.emplace_back("Algorithms Study", "Study",    4, 8);
        activities.emplace_back("Morning Gym",      "Physical", 1, 6);
        activities.emplace_back("City Day Trip",    "Travel",   3, 5);
        activities.emplace_back("Reply Emails",     "Other",    1, 4);
        activities.emplace_back("ML Online Course", "Study",    2, 9);
        activities.emplace_back("Grocery Run",      "Travel",   1, 3);
        activities.emplace_back("Evening Run",      "Physical", 1, 7);
        energyCap = 10;
        timeCap   = 8;
        cout << "  ✓ Sample data loaded (7 tasks). Energy: 10  Time: 8h\n";
    }

    // ── Print application header ─────────────────────────────
    void printHeader() const {
        cout << "\n";
        separator(true);
        cout << "        COGNITIVE TASK SCHEDULER  v2.0\n";
        cout << "     Greedy + Dynamic Programming Engine\n";
        separator(true);
        if (energyCap > 0)
            cout << "  Capacity → Energy: " << energyCap
                 << "  |  Time: " << timeCap << "h"
                 << "  |  Tasks: " << activities.size() << "\n";
    }

    // ── Print main menu ──────────────────────────────────────
    void printMenu() const {
        cout << "\n";
        separator();
        cout << "  1. Add Activity\n";
        cout << "  2. View All Activities\n";
        cout << "  3. Remove Activity\n";
        cout << "  4. Set Capacity (Energy & Time)\n";
        cout << "  5. Run Scheduler (Greedy + DP)\n";
        cout << "  6. Save Tasks to File\n";
        cout << "  7. Load Tasks from File\n";
        cout << "  8. Load Sample Data\n";
        cout << "  9. Exit\n";
        separator();
        cout << "  Choice: ";
    }

public:
    // ── Main application loop ────────────────────────────────
    void run() {
        printHeader();
        cout << "\n  Welcome! Use the menu to manage and schedule your tasks.\n";

        while (true) {
            printHeader();
            printMenu();

            int choice;
            if (!(cin >> choice)) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                continue;
            }
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            cout << "\n";
            switch (choice) {
                case 1: addActivity();    break;
                case 2: listActivities(); break;
                case 3: removeActivity(); break;
                case 4: setCapacity();    break;
                case 5: runSchedulers();  break;
                case 6: saveTasks();      break;
                case 7: loadTasks();      break;
                case 8: loadSampleData(); break;
                case 9:
                    cout << "  Goodbye! Plan smart, think less, achieve more.\n\n";
                    return;
                default:
                    cout << "  ✗ Invalid choice. Enter 1–9.\n";
            }

            // Pause before redrawing menu
            cout << "\n  Press Enter to continue...";
            cin.get();
        }
    }
};

// ============================================================
//  ENTRY POINT
// ============================================================
int main() {
    UserInterface ui;
    ui.run();
    return 0;
}

