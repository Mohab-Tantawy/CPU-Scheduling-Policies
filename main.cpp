#include <iostream>
#include <vector>
#include <queue>
#include <deque>
#include <string>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <climits>
#include <limits>

using namespace std;
struct Process
{
    char name;
    int arrival;
    int service;
    int remaining;
    int finish = -1;
    int firstStart = -1;
    int priority = 0;
};
struct Policy
{
    int number;
    int parameter = 0;
};
struct Result
{
    Policy policy;
    vector<Process> processes;
    vector<string> timeline;
};

vector<Process> originalProcesses;
vector<Policy> policies;
vector<Result> results;

string mode;
int lastInstant;
int processCount;

vector<string> split(const string &line, char delimiter)
{
    vector<string> parts;
    string item;
    stringstream ss(line);

    while (getline(ss, item, delimiter))
    {
        size_t first = item.find_first_not_of(" \t\r");
        size_t last = item.find_last_not_of(" \t\r");

        if (first == string::npos)
            parts.push_back("");
        else
            parts.push_back(item.substr(first, last - first + 1));
    }
    return parts;
}

vector<Process> makeProcesses()
{
    vector<Process> p = originalProcesses;

    for (auto &process : p)
    {
        process.remaining = process.service;
        process.finish = -1;
        process.firstStart = -1;
        process.priority = process.service;
    }
    return p;
}

void addReadyMarks(vector<Process> &p, string &column, int time, int runningIndex)
{
    for (int i = 0; i < (int)p.size(); i++)
    {
        if (i == runningIndex)
        {
            column[i] = '*';
        }
        else if (p[i].arrival <= time && p[i].remaining > 0)
        {
            column[i] = '.';
        }
    }
}

bool allFinished(const vector<Process> &p)
{
    for (const auto &process : p)
    {
        if (process.remaining > 0)
            return false;
    }
    return true;
}

void saveColumn(vector<string> &timeline, const string &column)
{
    timeline.push_back(column);
}

// 1.FCFS
Result runFCFS(Policy policy)
{
    vector<Process> p = makeProcesses();
    vector<string> timeline;
    int current = -1;

    for (int t = 0; t < lastInstant; t++)
    {
        if (current == -1 || p[current].remaining == 0)
        {
            current = -1;

            for (int i = 0; i < processCount; i++)
            {
                if (p[i].arrival <= t && p[i].remaining > 0)
                {
                    current = i;
                    break;
                }
            }
        }
        string column(processCount, ' ');
        addReadyMarks(p, column, t, current);

        if (current != -1)
        {
            if (p[current].firstStart == -1)
                p[current].firstStart = t;
            p[current].remaining--;

            if (p[current].remaining == 0)
                p[current].finish = t + 1;
        }
        saveColumn(timeline, column);
    }
    return {policy, p, timeline};
}

// 2.Round Robin
Result runRR(Policy policy)
{
    vector<Process> p = makeProcesses();
    vector<string> timeline;
    queue<int> ready;
    vector<bool> inQueue(processCount, false);

    int current = -1;
    int usedQuantum = 0;
    int q = max(1, policy.parameter);

    for (int t = 0; t < lastInstant; t++)
    {
        for (int i = 0; i < processCount; i++)
        {
            if (p[i].arrival == t && p[i].remaining > 0 && !inQueue[i] && i != current)
            {
                ready.push(i);
                inQueue[i] = true;
            }
        }
        if (current == -1 && !ready.empty())
        {
            current = ready.front();
            ready.pop();
            inQueue[current] = false;
            usedQuantum = 0;
        }

        string column(processCount, ' ');
        addReadyMarks(p, column, t, current);

        if (current != -1)
        {
            if (p[current].firstStart == -1)
                p[current].firstStart = t;
            p[current].remaining--;
            usedQuantum++;

            if (p[current].remaining == 0)
            {
                p[current].finish = t + 1;
                current = -1;
                usedQuantum = 0;
            }
            else if (usedQuantum == q)
            {
                ready.push(current);
                inQueue[current] = true;
                current = -1;
                usedQuantum = 0;
            }
        }
        saveColumn(timeline, column);
    }
    return {policy, p, timeline};
}

// 3. SPN
Result runSPN(Policy policy)
{
    vector<Process> p = makeProcesses();
    vector<string> timeline;
    int current = -1;

    for (int t = 0; t < lastInstant; t++)
    {
        if (current == -1 || p[current].remaining == 0)
        {
            current = -1;
            int best = numeric_limits<int>::max();

            for (int i = 0; i < processCount; i++)
            {
                if (p[i].arrival <= t && p[i].remaining > 0 && p[i].service < best)
                {
                    best = p[i].service;
                    current = i;
                }
            }
        }
        string column(processCount, ' ');
        addReadyMarks(p, column, t, current);

        if (current != -1)
        {
            if (p[current].firstStart == -1)
                p[current].firstStart = t;
            p[current].remaining--;

            if (p[current].remaining == 0)
                p[current].finish = t + 1;
        }
        saveColumn(timeline, column);
    }
    return {policy, p, timeline};
}

// 4. SRT

Result runSRT(Policy policy)
{
    vector<Process> p = makeProcesses();
    vector<string> timeline;

    for (int t = 0; t < lastInstant; t++)
    {
        int current = -1;
        int shortest = numeric_limits<int>::max();

        for (int i = 0; i < processCount; i++)
        {
            if (p[i].arrival <= t && p[i].remaining > 0 && p[i].remaining < shortest)
            {
                shortest = p[i].remaining;
                current = i;
            }
        }

        string column(processCount, ' ');
        addReadyMarks(p, column, t, current);

        if (current != -1)
        {
            if (p[current].firstStart == -1)
                p[current].firstStart = t;
            p[current].remaining--;

            if (p[current].remaining == 0)
                p[current].finish = t + 1;
        }
        saveColumn(timeline, column);
    }
    return {policy, p, timeline};
}

// 5. HRRN
Result runHRRN(Policy policy)
{
    vector<Process> p = makeProcesses();
    vector<string> timeline;
    int current = -1;

    for (int t = 0; t < lastInstant; t++)
    {
        if (current == -1 || p[current].remaining == 0)
        {
            current = -1;
            double bestRatio = -1.0;

            for (int i = 0; i < processCount; i++)
            {
                if (p[i].arrival <= t && p[i].remaining > 0)
                {
                    int waiting = t - p[i].arrival;
                    double ratio = (double)(waiting + p[i].service) / p[i].service;
                    if (ratio > bestRatio)
                    {
                        bestRatio = ratio;
                        current = i;
                    }
                }
            }
        }

        string column(processCount, ' ');
        addReadyMarks(p, column, t, current);

        if (current != -1)
        {
            if (p[current].firstStart == -1)
                p[current].firstStart = t;
            p[current].remaining--;

            if (p[current].remaining == 0)
                p[current].finish = t + 1;
        }
        saveColumn(timeline, column);
    }
    return {policy, p, timeline};
}

// 6 and 7. feedback
Result runFeedback(Policy policy)
{
    vector<Process> p = makeProcesses();
    vector<string> timeline;

    const int LEVELS = 32;
    vector<deque<int>> queues(LEVELS);

    int current = -1;
    int currentLevel = 0;
    int usedQuantum = 0;

    auto quantumForLevel = [&](int level)
    {
        if (policy.number == 6)
            return 1;

        // Avoid overflow for unusually large levels.
        return (int)min((long long)INT_MAX,
                        1LL << min(level, 30));
    };

    for (int t = 0; t < lastInstant; t++)
    {
        // New processes always enter the top queue.
        for (int i = 0; i < processCount; i++)
        {
            if (p[i].arrival == t && p[i].remaining > 0)
                queues[0].push_back(i);
        }

        // A process in a lower queue is interrupted by a higher queue.
        if (current != -1)
        {
            bool higherQueueReady = false;

            for (int level = 0; level < currentLevel; level++)
            {
                if (!queues[level].empty())
                {
                    higherQueueReady = true;
                    break;
                }
            }

            if (higherQueueReady)
            {
                queues[currentLevel].push_front(current);
                current = -1;
                usedQuantum = 0;
            }
        }

        if (current == -1)
        {
            for (int level = 0; level < LEVELS; level++)
            {
                if (!queues[level].empty())
                {
                    current = queues[level].front();
                    queues[level].pop_front();
                    currentLevel = level;
                    usedQuantum = 0;
                    break;
                }
            }
        }

        string column(processCount, ' ');
        addReadyMarks(p, column, t, current);

        if (current != -1)
        {
            if (p[current].firstStart == -1)
                p[current].firstStart = t;

            p[current].remaining--;
            usedQuantum++;

            if (p[current].remaining == 0)
            {
                p[current].finish = t + 1;
                current = -1;
                usedQuantum = 0;
            }
            else if (usedQuantum == quantumForLevel(currentLevel))
            {
                int nextLevel = min(currentLevel + 1, LEVELS - 1);
                queues[nextLevel].push_back(current);
                current = -1;
                usedQuantum = 0;
            }
        }

        saveColumn(timeline, column);
    }

    return {policy, p, timeline};
}

// 8. Aging
Result runAging(Policy policy)
{
    vector<Process> p = makeProcesses();
    vector<string> timeline;

    int current = -1;
    int usedQuantum = 0;
    int q = max(1, policy.parameter);
    int lastSelected = -1;

    for (int t = 0; t < lastInstant; t++)
    {
        // Choose a new process whenever the previous time slice ends.
        if (current == -1)
        {
            if (lastSelected != -1 && p[lastSelected].remaining > 0)
                p[lastSelected].priority = p[lastSelected].service;

            // Waiting processes become more important by one priority point.
            for (int i = 0; i < processCount; i++)
            {
                if (p[i].arrival <= t && p[i].remaining > 0 &&
                    i != lastSelected)
                {
                    p[i].priority++;
                }
            }

            int highestPriority = numeric_limits<int>::min();

            for (int i = 0; i < processCount; i++)
            {
                if (p[i].arrival <= t && p[i].remaining > 0)
                    highestPriority = max(highestPriority, p[i].priority);
            }

            // Start searching after the last process to rotate equal priorities.
            for (int offset = 1; offset <= processCount; offset++)
            {
                int i = (lastSelected + offset + processCount) % processCount;

                if (p[i].arrival <= t && p[i].remaining > 0 &&
                    p[i].priority == highestPriority)
                {
                    current = i;
                    break;
                }
            }

            usedQuantum = 0;
            lastSelected = current;
        }

        string column(processCount, ' ');
        addReadyMarks(p, column, t, current);

        if (current != -1)
        {
            if (p[current].firstStart == -1)
                p[current].firstStart = t;

            p[current].remaining--;
            usedQuantum++;

            if (p[current].remaining == 0)
            {
                p[current].finish = t + 1;
                lastSelected = current;
                current = -1;
                usedQuantum = 0;
            }
            else if (usedQuantum == q)
            {
                lastSelected = current;
                current = -1;
                usedQuantum = 0;
            }
        }

        saveColumn(timeline, column);
    }

    return {policy, p, timeline};
}

string policyName(const Policy &policy)
{
    switch (policy.number)
    {
    case 1:
        return "FCFS";
    case 2:
        return "RR-" + to_string(policy.parameter);
    case 3:
        return "SPN";
    case 4:
        return "SRT";
    case 5:
        return "HRRN";
    case 6:
        return "FB-1";
    case 7:
        return "FB-2i";
    case 8:
        return "Aging-" + to_string(policy.parameter);
    default:
        return "Unknown";
    }
}

Result runPolicy(const Policy &policy)
{
    switch (policy.number)
    {
    case 1:
        return runFCFS(policy);
    case 2:
        return runRR(policy);
    case 3:
        return runSPN(policy);
    case 4:
        return runSRT(policy);
    case 5:
        return runHRRN(policy);
    case 6:
    case 7:
        return runFeedback(policy);
    case 8:
        return runAging(policy);
    default:
        return {policy, makeProcesses(), {}};
    }
}

void printTrace()
{
    // . = ready process
    // * = running process
    // blank = not ready process
    cout << "Time";
    for (int t = 0; t < lastInstant; t++)
        cout << setw(3) << t;
    cout << "\n";

    for (const auto &result : results)
    {
        cout << policyName(result.policy) << "\n";

        for (int i = 0; i < processCount; i++)
        {
            cout << originalProcesses[i].name << "   ";

            for (int t = 0; t < lastInstant; t++)
                cout << setw(3) << result.timeline[t][i];

            cout << "\n";
        }
    }
}

void printStats()
{
    cout << fixed << setprecision(2);

    for (const auto &result : results)
    {
        cout << "\n"
             << policyName(result.policy) << "\n";
        cout << "Process  Arrival  Service  Finish  Turnaround  NormTurn\n";

        double totalTurnaround = 0.0;
        double totalNormTurn = 0.0;
        int completed = 0;

        for (const auto &p : result.processes)
        {
            if (p.finish == -1)
                continue;

            int turnaround = p.finish - p.arrival;
            double normTurn = (double)turnaround / p.service;

            cout << setw(7) << p.name
                 << setw(9) << p.arrival
                 << setw(9) << p.service
                 << setw(8) << p.finish
                 << setw(12) << turnaround
                 << setw(10) << normTurn << "\n";

            totalTurnaround += turnaround;
            totalNormTurn += normTurn;
            completed++;
        }

        if (completed > 0)
        {
            cout << "Average";
            cout << setw(35) << totalTurnaround / completed
                 << setw(10) << totalNormTurn / completed << "\n";
        }
    }
}

int main()
{
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string line;

    // read output mode.
    if (!getline(cin, mode))
        return 0;

    // read the scheduling policies.
    if (!getline(cin, line))
        return 0;

    vector<string> policyParts = split(line, ',');

    for (const string &part : policyParts)
    {
        if (part.empty())
            continue;

        vector<string> values = split(part, '-');
        Policy policy;
        policy.number = stoi(values[0]);
        policy.parameter = (values.size() > 1) ? stoi(values[1]) : 0;
        policies.push_back(policy);
    }

    // read simulation length and number of processes.
    if (!(cin >> lastInstant >> processCount))
        return 0;

    // read process information.
    for (int i = 0; i < processCount; i++)
    {
        string processLine;
        cin >> processLine;

        vector<string> values = split(processLine, ',');

        if (values.size() < 3)
            return 0;

        Process p;
        p.name = values[0][0];
        p.arrival = stoi(values[1]);
        p.service = stoi(values[2]);
        p.remaining = p.service;
        p.priority = p.service;

        originalProcesses.push_back(p);
    }

    for (const Policy &policy : policies)
        results.push_back(runPolicy(policy));

    if (mode == "trace")
        printTrace();
    else if (mode == "stats")
        printStats();

    return 0;
}