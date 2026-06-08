#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <limits>
#include <iomanip>
#include <set>
#include <queue>

using namespace std;

struct Process
{
    int pid;
    int arrival;
    int burst;
    int priority;
    int remaining;
    int start_time;
    int finish_time;
    int turnaround;
    int waiting;
    int response;
    bool started;

    Process() : pid(0), arrival(0), burst(0), priority(0), remaining(0),
                start_time(-1), finish_time(-1), turnaround(0), waiting(0),
                response(0), started(false) {}

    Process(int p, int a, int b, int pr) : pid(p), arrival(a), burst(b), priority(pr),
                                           remaining(b), start_time(-1), finish_time(-1), turnaround(0), waiting(0),
                                           response(0), started(false) {}
};

vector<Process> fresh_copy(const vector<Process> &original)
{
    vector<Process> copy;
    for (const auto &p : original)
    {
        copy.push_back(p);
        copy.back().remaining = p.burst;
        copy.back().start_time = -1;
        copy.back().finish_time = -1;
        copy.back().started = false;
    }
    return copy;
}

void compute_metrics(vector<Process> &procs)
{
    for (auto &p : procs)
    {
        p.turnaround = p.finish_time - p.arrival;
        p.waiting = p.turnaround - p.burst;
        p.response = p.start_time - p.arrival;
    }
}

bool read_input(const string &filename, vector<Process> &processes)
{
    ifstream infile(filename);
    if (!infile.is_open())
    {
        cerr << "Error: Cannot open file " << filename << endl;
        return false;
    }

    string line;
    if (!getline(infile, line))
    {
        cerr << "Error: Empty file." << endl;
        return false;
    }

    set<int> pids;
    int line_num = 1;
    while (getline(infile, line))
    {
        line_num++;
        if (line.empty())
            continue;
        istringstream iss(line);
        int p, a, b, pr;
        if (!(iss >> p >> a >> b >> pr))
        {
            cerr << "Error: Invalid format at line " << line_num << endl;
            return false;
        }
        if (a < 0 || b <= 0 || pr < 0)
        {
            cerr << "Error: Invalid values (negative or zero burst) at line " << line_num << endl;
            return false;
        }
        if (pids.find(p) != pids.end())
        {
            cerr << "Error: Duplicate PID " << p << " at line " << line_num << endl;
            return false;
        }
        pids.insert(p);
        processes.emplace_back(p, a, b, pr);
    }
    if (processes.empty())
    {
        cerr << "Error: No processes found." << endl;
        return false;
    }
    return true;
}

void print_results(const vector<Process> &procs, const vector<pair<int, int>> &gantt)
{
    cout << "\nGantt Chart:\n";
    for (size_t i = 0; i < gantt.size(); i++)
    {
        if (i > 0)
            cout << " | ";
        cout << gantt[i].first;
        if (gantt[i].second == -1)
        {
            cout << " | IDLE";
        }
        else
        {
            cout << " | P" << gantt[i].second;
        }
    }
    if (!gantt.empty())
    {
        cout << " | " << gantt.back().first + (gantt.back().second == -1 ? 0 : 0);
        int last_time = 0;
        for (const auto &p : procs)
        {
            if (p.finish_time > last_time)
                last_time = p.finish_time;
        }
        cout << " | " << last_time;
    }
    cout << "\n\n";

    cout << left << setw(8) << "PID" << setw(12) << "Waiting" << setw(15) << "Turnaround" << setw(12) << "Response" << endl;
    double avg_wait = 0, avg_turn = 0, avg_resp = 0;
    for (const auto &p : procs)
    {
        cout << setw(8) << p.pid << setw(12) << p.waiting << setw(15) << p.turnaround << setw(12) << p.response << endl;
        avg_wait += p.waiting;
        avg_turn += p.turnaround;
        avg_resp += p.response;
    }
    int n = procs.size();
    cout << fixed << setprecision(2);
    cout << "\nAverage Waiting Time: " << avg_wait / n << endl;
    cout << "Average Turnaround Time: " << avg_turn / n << endl;
    cout << "Average Response Time: " << avg_resp / n << endl;
}

pair<vector<Process>, vector<pair<int, int>>> fcfs(vector<Process> procs)
{
    procs = fresh_copy(procs);
    sort(procs.begin(), procs.end(), [](const Process &a, const Process &b)
         {
        if (a.arrival != b.arrival) return a.arrival < b.arrival;
        return a.pid < b.pid; });

    int current_time = 0;
    size_t idx = 0;
    vector<pair<int, int>> gantt;
    int n = procs.size();

    while (idx < n)
    {
        if (current_time < procs[idx].arrival)
        {
            gantt.push_back({current_time, -1});
            current_time = procs[idx].arrival;
        }
        gantt.push_back({current_time, procs[idx].pid});
        procs[idx].start_time = current_time;
        current_time += procs[idx].burst;
        procs[idx].finish_time = current_time;
        procs[idx].remaining = 0;
        idx++;
    }
    compute_metrics(procs);
    return {procs, gantt};
}

pair<vector<Process>, vector<pair<int, int>>> sjf_nonpreempt(vector<Process> procs)
{
    procs = fresh_copy(procs);
    int n = procs.size();
    int current_time = 0;
    int completed = 0;
    vector<bool> done(n, false);
    vector<pair<int, int>> gantt;

    while (completed < n)
    {
        int best_idx = -1;
        int min_burst = numeric_limits<int>::max();
        for (int i = 0; i < n; i++)
        {
            if (!done[i] && procs[i].arrival <= current_time && procs[i].burst < min_burst)
            {
                min_burst = procs[i].burst;
                best_idx = i;
            }
        }
        if (best_idx == -1)
        {
            int next_arrival = numeric_limits<int>::max();
            for (int i = 0; i < n; i++)
            {
                if (!done[i] && procs[i].arrival < next_arrival)
                {
                    next_arrival = procs[i].arrival;
                }
            }
            if (next_arrival > current_time)
            {
                gantt.push_back({current_time, -1});
                current_time = next_arrival;
            }
            continue;
        }
        gantt.push_back({current_time, procs[best_idx].pid});
        procs[best_idx].start_time = current_time;
        current_time += procs[best_idx].burst;
        procs[best_idx].finish_time = current_time;
        procs[best_idx].remaining = 0;
        done[best_idx] = true;
        completed++;
    }
    compute_metrics(procs);
    return {procs, gantt};
}

pair<vector<Process>, vector<pair<int, int>>> srtf(vector<Process> procs)
{
    procs = fresh_copy(procs);
    int n = procs.size();
    int current_time = 0;
    int completed = 0;
    vector<pair<int, int>> gantt;
    int prev_pid = -1;

    while (completed < n)
    {
        int best_idx = -1;
        int min_rem = numeric_limits<int>::max();
        for (int i = 0; i < n; i++)
        {
            if (procs[i].arrival <= current_time && procs[i].remaining > 0)
            {
                if (procs[i].remaining < min_rem)
                {
                    min_rem = procs[i].remaining;
                    best_idx = i;
                }
            }
        }
        if (best_idx == -1)
        {
            int next_arrival = numeric_limits<int>::max();
            for (int i = 0; i < n; i++)
            {
                if (procs[i].remaining > 0 && procs[i].arrival < next_arrival)
                {
                    next_arrival = procs[i].arrival;
                }
            }
            if (next_arrival > current_time)
            {
                gantt.push_back({current_time, -1});
                current_time = next_arrival;
            }
            continue;
        }

        if (!procs[best_idx].started)
        {
            procs[best_idx].start_time = current_time;
            procs[best_idx].started = true;
        }

        if (procs[best_idx].pid != prev_pid)
        {
            gantt.push_back({current_time, procs[best_idx].pid});
            prev_pid = procs[best_idx].pid;
        }

        procs[best_idx].remaining--;
        current_time++;

        if (procs[best_idx].remaining == 0)
        {
            procs[best_idx].finish_time = current_time;
            completed++;
            prev_pid = -1;
        }
    }
    vector<pair<int, int>> merged;
    if (!gantt.empty())
    {
        merged.push_back(gantt[0]);
        for (size_t i = 1; i < gantt.size(); i++)
        {
            if (gantt[i].second == merged.back().second)
            {
                continue;
            }
            else
            {
                merged.push_back(gantt[i]);
            }
        }
    }
    compute_metrics(procs);
    return {procs, merged};
}

pair<vector<Process>, vector<pair<int, int>>> rr(vector<Process> procs, int quantum)
{
    procs = fresh_copy(procs);
    int n = procs.size();
    int current_time = 0;
    int completed = 0;
    queue<int> ready_queue;
    vector<bool> in_queue(n, false);
    for (int i = 0; i < n; i++)
    {
        if (procs[i].arrival == 0)
        {
            ready_queue.push(i);
            in_queue[i] = true;
        }
    }
    vector<int> sorted_by_arrival(n);
    for (int i = 0; i < n; i++)
        sorted_by_arrival[i] = i;
    sort(sorted_by_arrival.begin(), sorted_by_arrival.end(), [&](int a, int b) { 
        return procs[a].arrival < procs[b].arrival;
    });
    size_t next_arrival_idx = 0;

    vector<pair<int, int>> gantt;
    int prev_pid = -1;

    while (completed < n)
    {
        if (ready_queue.empty())
        {
            while (next_arrival_idx < sorted_by_arrival.size() && procs[sorted_by_arrival[next_arrival_idx]].arrival <= current_time)
                next_arrival_idx++;
            if (next_arrival_idx < sorted_by_arrival.size())
            {
                int next_time = procs[sorted_by_arrival[next_arrival_idx]].arrival;
                gantt.push_back({current_time, -1});
                current_time = next_time;
                for (int i = 0; i < n; i++)
                {
                    if (!in_queue[i] && procs[i].arrival <= current_time && procs[i].remaining > 0)
                    {
                        ready_queue.push(i);
                        in_queue[i] = true;
                    }
                }
                continue;
            }
            else
            {
                break;
            }
        }

        int idx = ready_queue.front();
        ready_queue.pop();
        in_queue[idx] = false;

        if (!procs[idx].started)
        {
            procs[idx].start_time = current_time;
            procs[idx].started = true;
        }

        if (procs[idx].pid != prev_pid)
        {
            gantt.push_back({current_time, procs[idx].pid});
            prev_pid = procs[idx].pid;
        }

        int exec_time = min(quantum, procs[idx].remaining);
        current_time += exec_time;
        procs[idx].remaining -= exec_time;

        for (size_t i = 0; i < sorted_by_arrival.size(); i++)
        {
            int j = sorted_by_arrival[i];
            if (!in_queue[j] && procs[j].arrival <= current_time && procs[j].arrival > current_time - exec_time && procs[j].remaining > 0)
            {
                ready_queue.push(j);
                in_queue[j] = true;
            }
        }
        if (procs[idx].remaining > 0)
        {
            ready_queue.push(idx);
            in_queue[idx] = true;
        }
        else
        {
            procs[idx].finish_time = current_time;
            completed++;
            prev_pid = -1;
        }
    }
    vector<pair<int, int>> merged;
    if (!gantt.empty())
    {
        merged.push_back(gantt[0]);
        for (size_t i = 1; i < gantt.size(); i++)
        {
            if (gantt[i].second == merged.back().second)
                continue;
            merged.push_back(gantt[i]);
        }
    }
    compute_metrics(procs);
    return {procs, merged};
}
pair<vector<Process>, vector<pair<int, int>>> priority_nonpreempt(vector<Process> procs)
{
    procs = fresh_copy(procs);
    int n = procs.size();
    int current_time = 0;
    int completed = 0;
    vector<bool> done(n, false);
    vector<pair<int, int>> gantt;

    while (completed < n)
    {
        int best_idx = -1;
        int highest_priority = numeric_limits<int>::max();
        for (int i = 0; i < n; i++)
        {
            if (!done[i] && procs[i].arrival <= current_time && procs[i].priority < highest_priority)
            {
                highest_priority = procs[i].priority;
                best_idx = i;
            }
        }
        if (best_idx == -1)
        {
            int next_arrival = numeric_limits<int>::max();
            for (int i = 0; i < n; i++)
            {
                if (!done[i] && procs[i].arrival < next_arrival)
                {
                    next_arrival = procs[i].arrival;
                }
            }
            if (next_arrival > current_time)
            {
                gantt.push_back({current_time, -1});
                current_time = next_arrival;
            }
            continue;
        }
        gantt.push_back({current_time, procs[best_idx].pid});
        procs[best_idx].start_time = current_time;
        current_time += procs[best_idx].burst;
        procs[best_idx].finish_time = current_time;
        procs[best_idx].remaining = 0;
        done[best_idx] = true;
        completed++;
    }
    compute_metrics(procs);
    return {procs, gantt};
}

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        cerr << "Usage: " << argv[0] << " <input_file>" << endl;
        return 1;
    }

    vector<Process> processes;
    if (!read_input(argv[1], processes))
    {
        return 1;
    }

    cout << "Loaded " << processes.size() << " processes.\n";
    int choice;
    do
    {
        cout << "\nSelect Scheduling Algorithm:\n";
        cout << "1. FCFS\n";
        cout << "2. SJF (Non-preemptive)\n";
        cout << "3. SRTF (Preemptive SJF)\n";
        cout << "4. Round Robin\n";
        cout << "5. Priority (Non-preemptive)\n";
        cout << "6. Run All\n";
        cout << "0. Exit\n";
        cout << "Enter choice: ";
        cin >> choice;

        if (cin.fail())
        {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input.\n";
            continue;
        }

        pair<vector<Process>, vector<pair<int, int>>> result;

        switch (choice)
        {
        case 1:
            result = fcfs(processes);
            print_results(result.first, result.second);
            break;
        case 2:
            result = sjf_nonpreempt(processes);
            print_results(result.first, result.second);
            break;
        case 3:
            result = srtf(processes);
            print_results(result.first, result.second);
            break;
        case 4:
        {
            int quantum;
            cout << "Enter time quantum: ";
            cin >> quantum;
            if (quantum <= 0)
            {
                cout << "Quantum must be positive.\n";
                break;
            }
            result = rr(processes, quantum);
            print_results(result.first, result.second);
            break;
        }
        case 5:
            result = priority_nonpreempt(processes);
            print_results(result.first, result.second);
            break;
        case 6:
        {
            cout << "\n===== FCFS =====\n";
            result = fcfs(processes);
            print_results(result.first, result.second);
            cout << "\n===== SJF (Non-preemptive) =====\n";
            result = sjf_nonpreempt(processes);
            print_results(result.first, result.second);
            cout << "\n===== SRTF =====\n";
            result = srtf(processes);
            print_results(result.first, result.second);
            cout << "\n===== Round Robin (quantum=2) =====\n";
            result = rr(processes, 2);
            print_results(result.first, result.second);
            cout << "\n===== Priority Non-preemptive =====\n";
            result = priority_nonpreempt(processes);
            print_results(result.first, result.second);
            break;
        }
        case 0:
            cout << "Exiting.\n";
            break;
        default:
            cout << "Invalid choice.\n";
        }
    } while (choice != 0);

    return 0;
}
