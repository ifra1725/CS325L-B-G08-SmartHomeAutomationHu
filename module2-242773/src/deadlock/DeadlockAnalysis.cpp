#include <iostream>
#include <vector>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>

using namespace std;
using Matrix = vector<vector<int>>;

bool bankersSafety(
    const Matrix& allocation,
    const Matrix& maximum,
    const vector<int>& available,
    vector<int>& safeSequence)
{
    int n = allocation.size();
    int m = available.size();

    Matrix need(n, vector<int>(m));

    for (int i = 0; i < n; i++)
        for (int j = 0; j < m; j++)
            need[i][j] = maximum[i][j] - allocation[i][j];

    vector<int> work = available;
    vector<bool> finish(n, false);

    while (safeSequence.size() < static_cast<size_t>(n)) {
        bool found = false;

        for (int i = 0; i < n; i++) {
            if (finish[i]) continue;

            bool canFinish = true;
            for (int j = 0; j < m; j++) {
                if (need[i][j] > work[j]) {
                    canFinish = false;
                    break;
                }
            }

            if (canFinish) {
                for (int j = 0; j < m; j++)
                    work[j] += allocation[i][j];

                finish[i] = true;
                safeSequence.push_back(i);
                found = true;
            }
        }

        if (!found) return false;
    }

    return true;
}

vector<int> detectDeadlock(
    const Matrix& allocation,
    const Matrix& request,
    const vector<int>& available)
{
    int n = allocation.size();
    int m = available.size();

    vector<int> work = available;
    vector<bool> finish(n, false);

    for (int i = 0; i < n; i++) {
        bool hasResources = false;
        for (int j = 0; j < m; j++)
            if (allocation[i][j] > 0) hasResources = true;

        finish[i] = !hasResources;
    }

    bool found;
    do {
        found = false;

        for (int i = 0; i < n; i++) {
            if (finish[i]) continue;

            bool canFinish = true;
            for (int j = 0; j < m; j++) {
                if (request[i][j] > work[j]) {
                    canFinish = false;
                    break;
                }
            }

            if (canFinish) {
                for (int j = 0; j < m; j++)
                    work[j] += allocation[i][j];

                finish[i] = true;
                found = true;
            }
        }
    } while (found);

    vector<int> deadlocked;
    for (int i = 0; i < n; i++)
        if (!finish[i]) deadlocked.push_back(i);

    return deadlocked;
}

struct TestData {
    Matrix allocation;
    Matrix maximum;
    Matrix request;
    vector<int> available;
    vector<int> detectionAvailable;
};

TestData makeTestData(int processCount) {
    TestData data;
    data.available = {processCount, processCount, processCount};
    data.detectionAvailable = {0, 0, 0};

    for (int i = 0; i < processCount; i++) {
        int a = 1 + (i % 3);
        int b = 1 + ((i + 1) % 3);
        int c = 1 + ((i + 2) % 3);

        data.allocation.push_back({a, b, c});
        data.maximum.push_back({a + 1, b + 2, c + 1});

        // Each process requests more of a resource than is available.
        data.request.push_back({a + 1, b + 1, c + 1});
    }

    return data;
}

template <typename Function>
double measureAverageMs(Function function, int iterations = 5000) {
    volatile size_t checksum = 0;

    auto start = chrono::steady_clock::now();

    for (int i = 0; i < iterations; i++)
        checksum += function();

    auto end = chrono::steady_clock::now();

    (void)checksum;

    return chrono::duration<double, milli>(end - start).count()
           / iterations;
}

int main() {
    const vector<int> processCounts = {5, 10, 20, 50, 100};
    const int iterations = 5000;

    ofstream scaling("graphs/bankers_deadlock_scaling.csv");
    ofstream summary("graphs/bankers_deadlock_results.csv");

    if (!scaling || !summary) {
        cerr << "Error: Could not create result CSV files in graphs/.\n";
        return 1;
    }

    scaling << "Process_Count,Algorithm,Average_Time_ms,Iterations,Status\n";
    summary << "Algorithm,Status,Execution_Time_ms,Safe_Sequence,Blocked_Processes\n";

    cout << fixed << setprecision(6);
    cout << "\n===== PROCESS COUNT SCALING BENCHMARK =====\n";
    cout << "Average execution time in milliseconds (" << iterations
         << " iterations per measurement)\n\n";

    cout << left << setw(12) << "Processes"
         << setw(25) << "Banker's Safety (ms)"
         << setw(25) << "Deadlock Detection (ms)" << '\n';

    double fiveBankerMs = 0.0;
    double fiveDeadlockMs = 0.0;

    for (int n : processCounts) {
        TestData data = makeTestData(n);

        double bankerMs = measureAverageMs([&]() {
            vector<int> sequence;
            bool safe = bankersSafety(
                data.allocation, data.maximum, data.available, sequence);
            return sequence.size() + (safe ? 1U : 0U);
        }, iterations);

        double deadlockMs = measureAverageMs([&]() {
            vector<int> blocked = detectDeadlock(
                data.allocation, data.request, data.detectionAvailable);
            return blocked.size();
        }, iterations);

        scaling << n << ",Banker's Safety," << bankerMs
                << "," << iterations << ",SAFE\n";

        scaling << n << ",Deadlock Detection," << deadlockMs
                << "," << iterations << ",DEADLOCK DETECTED\n";

        cout << left << setw(12) << n
             << setw(25) << bankerMs
             << setw(25) << deadlockMs << '\n';

        if (n == 5) {
            fiveBankerMs = bankerMs;
            fiveDeadlockMs = deadlockMs;
        }
    }

    TestData original = makeTestData(5);
    vector<int> safeSequence;
    bool safe = bankersSafety(
        original.allocation, original.maximum,
        original.available, safeSequence);

    vector<int> blocked = detectDeadlock(
        original.allocation, original.request,
        original.detectionAvailable);

    ostringstream sequenceText, blockedText;

    if (safeSequence.empty()) sequenceText << "None";
    for (size_t i = 0; i < safeSequence.size(); i++) {
        if (i) sequenceText << " ";
        sequenceText << "P" << safeSequence[i];
    }

    if (blocked.empty()) blockedText << "None";
    for (size_t i = 0; i < blocked.size(); i++) {
        if (i) blockedText << " ";
        blockedText << "P" << blocked[i];
    }

    summary << fixed << setprecision(6);
    summary << "Banker's Safety," << (safe ? "SAFE" : "UNSAFE")
            << "," << fiveBankerMs << ","
            << sequenceText.str() << ",None\n";

    summary << "Deadlock Detection,"
            << (blocked.empty() ? "NO DEADLOCK" : "DEADLOCK DETECTED")
            << "," << fiveDeadlockMs << ",None,"
            << blockedText.str() << '\n';

    cout << "\n===== 5-PROCESS SUMMARY =====\n";
    cout << "Banker's Safety: " << (safe ? "SAFE" : "UNSAFE")
         << " | Average: " << fiveBankerMs << " ms\n";
    cout << "Deadlock Detection: "
         << (blocked.empty() ? "NO DEADLOCK" : "DEADLOCK DETECTED")
         << " | Average: " << fiveDeadlockMs << " ms\n";

    cout << "\nCSV files generated:\n";
    cout << "graphs/bankers_deadlock_results.csv\n";
    cout << "graphs/bankers_deadlock_scaling.csv\n";

    return 0;
}
