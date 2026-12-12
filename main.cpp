#include <algorithm>
#include <cstdio>
#include <deque>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

struct Process
{
    char name;
    int arrival;
    int service;
    int remaining;
    int finish;
};

struct Policy
{
    int number;
    int param;
};

struct Result
{
    Policy policy;
    vector<Process> procs;
    vector<string> timeline;
};

vector<Process> originalProcesses;
vector<Policy> policies;
int lastInstant = 0;
int n = 0;

vector<string> split(const string &text, char delim)
{
    vector<string> parts;
    string item;
    stringstream ss(text);
    while (getline(ss, item, delim))
    {
        size_t first = item.find_first_not_of(" \t\r\n");
        size_t last = item.find_last_not_of(" \t\r\n");
        if (first == string::npos)
            parts.push_back("");
        else
            parts.push_back(item.substr(first, last - first + 1));
    }
    return parts;
}

string policyName(const Policy &p)
{
    switch (p.number)
    {
    case 1:
        return "FCFS";
    case 2:
        return "RR-" + to_string(p.param);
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
        return "Aging";
    }
    return "?";
}

vector<Process> freshProcesses()
{
    vector<Process> list = originalProcesses;
    for (auto &p : list)
    {
        p.remaining = p.service;
        p.finish = -1;
    }
    return list;
}

int simulationLength(bool statsMode)
{
    if (!statsMode)
        return lastInstant;
    int latestArrival = 0;
    int totalService = 0;
    for (const auto &p : originalProcesses)
    {
        latestArrival = max(latestArrival, p.arrival);
        totalService += p.service;
    }
    return max(lastInstant, latestArrival + totalService + 1);
}

void recordTick(const vector<Process> &procs, int time, int running,
                vector<string> &timeline, bool neverFinishes = false)
{
    string column(n, ' ');
    for (int i = 0; i < n; i++)
    {
        if (i == running)
            column[i] = '*';
        else if (procs[i].arrival <= time && (neverFinishes || procs[i].remaining > 0))
            column[i] = '.';
    }
    timeline.push_back(column);
}

void runForOneTick(vector<Process> &procs, int i, int time)
{
    procs[i].remaining--;
    if (procs[i].remaining == 0)
        procs[i].finish = time + 1;
}

// 1. FCFS
Result runFCFS(Policy policy, int length)
{
    vector<Process> procs = freshProcesses();
    vector<string> timeline;
    int current = -1;

    for (int t = 0; t < length; t++)
    {
        if (current == -1 || procs[current].remaining == 0)
        {
            current = -1;
            for (int i = 0; i < n; i++)
            {
                if (procs[i].arrival > t || procs[i].remaining <= 0)
                    continue;
                if (current == -1 || procs[i].arrival < procs[current].arrival)
                    current = i;
            }
        }
        recordTick(procs, t, current, timeline);
        if (current != -1)
            runForOneTick(procs, current, t);
    }
    return {policy, procs, timeline};
}

// 2. Round Robin
Result runRR(Policy policy, int length)
{
    vector<Process> procs = freshProcesses();
    vector<string> timeline;
    deque<int> readyQueue;
    int quantum = max(1, policy.param);
    int current = -1;
    int usedSlice = 0;
    int preempted = -1;

    for (int t = 0; t < length; t++)
    {
        for (int i = 0; i < n; i++)
        {
            if (procs[i].arrival == t)
                readyQueue.push_back(i);
        }
        if (preempted != -1)
        {
            readyQueue.push_back(preempted);
            preempted = -1;
        }
        if (current == -1 && !readyQueue.empty())
        {
            current = readyQueue.front();
            readyQueue.pop_front();
            usedSlice = 0;
        }

        recordTick(procs, t, current, timeline);

        if (current != -1)
        {
            runForOneTick(procs, current, t);
            usedSlice++;
            if (procs[current].remaining == 0)
            {
                current = -1;
            }
            else if (usedSlice == quantum)
            {
                preempted = current;
                current = -1;
            }
        }
    }
    return {policy, procs, timeline};
}

// 3. SPN
Result runSPN(Policy policy, int length)
{
    vector<Process> procs = freshProcesses();
    vector<string> timeline;
    int current = -1;

    for (int t = 0; t < length; t++)
    {
        if (current == -1 || procs[current].remaining == 0)
        {
            current = -1;
            for (int i = 0; i < n; i++)
            {
                if (procs[i].arrival > t || procs[i].remaining <= 0)
                    continue;
                if (current == -1 || procs[i].service < procs[current].service)
                    current = i;
            }
        }
        recordTick(procs, t, current, timeline);
        if (current != -1)
            runForOneTick(procs, current, t);
    }
    return {policy, procs, timeline};
}

// 4. SRT
Result runSRT(Policy policy, int length)
{
    vector<Process> procs = freshProcesses();
    vector<string> timeline;
    int previous = -1;

    for (int t = 0; t < length; t++)
    {
        int current = -1;
        for (int i = 0; i < n; i++)
        {
            if (procs[i].arrival > t || procs[i].remaining <= 0)
                continue;
            if (current == -1 || procs[i].remaining < procs[current].remaining)
                current = i;
            else if (procs[i].remaining == procs[current].remaining && i == previous)
                current = i;
        }
        recordTick(procs, t, current, timeline);
        if (current != -1)
            runForOneTick(procs, current, t);
        previous = current;
    }
    return {policy, procs, timeline};
}

// 5. HRRN
Result runHRRN(Policy policy, int length)
{
    vector<Process> procs = freshProcesses();
    vector<string> timeline;
    int current = -1;

    for (int t = 0; t < length; t++)
    {
        if (current == -1 || procs[current].remaining == 0)
        {
            current = -1;
            double bestRatio = -1.0;
            for (int i = 0; i < n; i++)
            {
                if (procs[i].arrival > t || procs[i].remaining <= 0)
                    continue;
                double waited = t - procs[i].arrival;
                double ratio = (waited + procs[i].service) / procs[i].service;
                if (current == -1 || ratio > bestRatio)
                {
                    bestRatio = ratio;
                    current = i;
                }
            }
        }
        recordTick(procs, t, current, timeline);
        if (current != -1)
            runForOneTick(procs, current, t);
    }
    return {policy, procs, timeline};
}
// 6 and 7. feedback
Result runFeedback(Policy policy, int length)
{
    const int LEVELS = 40;
    vector<Process> procs = freshProcesses();
    vector<string> timeline;
    vector<deque<int>> queues(LEVELS);
    int current = -1;
    int level = 0;
    int usedSlice = 0;
    int preempted = -1;
    int preemptedLevel = 0;

    for (int t = 0; t < length; t++)
    {
        for (int i = 0; i < n; i++)
        {
            if (procs[i].arrival == t)
                queues[0].push_back(i);
        }

        if (preempted != -1)
        {
            bool someoneWaiting = false;
            for (int l = 0; l < LEVELS; l++)
            {
                if (!queues[l].empty())
                    someoneWaiting = true;
            }
            int target = someoneWaiting ? min(preemptedLevel + 1, LEVELS - 1) : preemptedLevel;
            queues[target].push_back(preempted);
            preempted = -1;
        }

        if (current == -1)
        {
            for (int l = 0; l < LEVELS; l++)
            {
                if (!queues[l].empty())
                {
                    current = queues[l].front();
                    queues[l].pop_front();
                    level = l;
                    usedSlice = 0;
                    break;
                }
            }
        }

        recordTick(procs, t, current, timeline);

        if (current != -1)
        {
            runForOneTick(procs, current, t);
            usedSlice++;
            int quantum = (policy.number == 6) ? 1 : (1 << min(level, 30));
            if (procs[current].remaining == 0)
            {
                current = -1;
            }
            else if (usedSlice == quantum)
            {
                preempted = current;
                preemptedLevel = level;
                current = -1;
            }
        }
    }
    return {policy, procs, timeline};
}

// 8. Aging
Result runAging(Policy policy, int length)
{
    vector<Process> procs = freshProcesses();
    vector<string> timeline;
    vector<int> priority(n, 0);
    vector<int> arrivalOrder(n, 0);
    vector<bool> isReady(n, false);
    int quantum = max(1, policy.param);
    int current = -1;
    int usedSlice = 0;
    int counter = 0;

    for (int t = 0; t < length; t++)
    {
        for (int i = 0; i < n; i++)
        {
            if (procs[i].arrival == t)
            {
                priority[i] = procs[i].service;
                isReady[i] = true;
                arrivalOrder[i] = counter++;
            }
        }

        if (current == -1 || usedSlice == quantum)
        {
            int previous = current;
            current = -1;

            if (previous != -1)
                priority[previous] = procs[previous].service;

            for (int i = 0; i < n; i++)
            {
                if (isReady[i])
                    priority[i]++;
            }

            if (previous != -1)
            {
                isReady[previous] = true;
                arrivalOrder[previous] = counter++;
            }

            int best = -1;
            for (int i = 0; i < n; i++)
            {
                if (!isReady[i])
                    continue;
                if (best == -1 || priority[i] > priority[best])
                {
                    best = i;
                }
                else if (priority[i] == priority[best])
                {
                    if (best == previous)
                        best = i;
                    else if (i != previous && arrivalOrder[i] < arrivalOrder[best])
                        best = i;
                }
            }

            if (best != -1)
            {
                current = best;
                isReady[best] = false;
                usedSlice = 0;
            }
        }

        recordTick(procs, t, current, timeline, true);
        if (current != -1)
            usedSlice++;
    }
    return {policy, procs, timeline};
}

Result runPolicy(const Policy &policy, bool statsMode)
{
    int length = simulationLength(statsMode);
    switch (policy.number)
    {
    case 1:
        return runFCFS(policy, length);
    case 2:
        return runRR(policy, length);
    case 3:
        return runSPN(policy, length);
    case 4:
        return runSRT(policy, length);
    case 5:
        return runHRRN(policy, length);
    case 6:
    case 7:
        return runFeedback(policy, length);
    default:
        return runAging(policy, lastInstant);
    }
}

void printTrace(const Result &result)
{
    printf("%-6s", policyName(result.policy).c_str());
    for (int t = 0; t <= lastInstant; t++)
        printf("%d ", t % 10);
    printf("\n");

    string line(2 * lastInstant + 8, '-');
    printf("%s\n", line.c_str());

    for (int i = 0; i < n; i++)
    {
        printf("%-6c|", originalProcesses[i].name);
        for (int t = 0; t < lastInstant; t++)
            printf("%c|", result.timeline[t][i]);
        printf(" \n");
    }
    printf("%s\n\n", line.c_str());
}

void printStats(const Result &result)
{
    printf("%s\n", policyName(result.policy).c_str());

    printf("%-11s|", "Process");
    for (const auto &p : result.procs)
        printf("  %c  |", p.name);

    printf("\n%-11s|", "Arrival");
    for (const auto &p : result.procs)
        printf("%3d  |", p.arrival);

    printf("\n%-11s|", "Service");
    for (const auto &p : result.procs)
        printf("%3d  |", p.service);

    printf(" Mean|\n%-11s|", "Finish");
    for (const auto &p : result.procs)
        printf("%3d  |", p.finish);

    printf("-----|\n%-11s|", "Turnaround");
    double turnaroundSum = 0;
    double normalizedSum = 0;
    vector<double> normalized;
    for (const auto &p : result.procs)
    {
        int turnaround = p.finish - p.arrival;
        double ratio = (double)turnaround / p.service;
        printf("%3d  |", turnaround);
        turnaroundSum += turnaround;
        normalizedSum += ratio;
        normalized.push_back(ratio);
    }
    printf("%5.2f|\n%-11s|", turnaroundSum / n, "NormTurn");

    for (double ratio : normalized)
        printf("%5.2f|", ratio);
    printf("%5.2f|\n\n", normalizedSum / n);
}

void readInput(string &mode)
{
    string line;
    getline(cin, mode);
    mode = split(mode, ',')[0];

    getline(cin, line);
    for (const string &part : split(line, ','))
    {
        if (part.empty())
            continue;
        vector<string> pieces = split(part, '-');
        Policy policy;
        policy.number = stoi(pieces[0]);
        policy.param = pieces.size() > 1 ? stoi(pieces[1]) : 0;
        policies.push_back(policy);
    }

    cin >> lastInstant >> n;
    for (int i = 0; i < n; i++)
    {
        string text;
        cin >> text;
        vector<string> fields = split(text, ',');
        if (fields.size() < 3)
            break;
        Process p;
        p.name = fields[0][0];
        p.arrival = stoi(fields[1]);
        p.service = stoi(fields[2]);
        p.remaining = p.service;
        p.finish = -1;
        originalProcesses.push_back(p);
    }
    n = (int)originalProcesses.size();
}

int main()
{
    string mode;
    readInput(mode);

    bool statsMode = (mode == "stats");
    for (const Policy &policy : policies)
    {
        Result result = runPolicy(policy, statsMode);
        if (statsMode)
            printStats(result);
        else
            printTrace(result);
    }
    return 0;
}