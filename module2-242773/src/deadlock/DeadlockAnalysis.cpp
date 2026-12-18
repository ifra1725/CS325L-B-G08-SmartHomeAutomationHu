
#include <iostream>
#include <vector>
#include <chrono>
#include <string>

using namespace std;
using Matrix = vector<vector<int>>;

// Banker's Safety Algorithm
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
    {
        for (int j = 0; j < m; j++)
        {
            need[i][j] = maximum[i][j] - allocation[i][j];
        }
    }

    vector<int> work = available;
    vector<bool> finish(n, false);

    while (safeSequence.size() < n)
    {
        bool found = false;

        for (int i = 0; i < n; i++)
        {
            if (finish[i])
                continue;

            bool canFinish = true;

            for (int j = 0; j < m; j++)
            {
                if (need[i][j] > work[j])
                {
                    canFinish = false;
                    break;
                }
            }

            if (canFinish)
            {
                for (int j = 0; j < m; j++)
                {
                    work[j] += allocation[i][j];
                }

                finish[i] = true;
                safeSequence.push_back(i);
                found = true;
            }
        }

        if (!found)
            return false;
    }

    return true;
}

// Deadlock Detection Algorithm
vector<int> detectDeadlock(
    const Matrix& allocation,
    const Matrix& request,
    const vector<int>& available)
{
    int n = allocation.size();
    int m = available.size();

    vector<int> work = available;
    vector<bool> finish(n, false);

    // Processes holding no resources can finish immediately.
    for (int i = 0; i < n; i++)
    {
        bool hasResources = false;

        for (int j = 0; j < m; j++)
        {
            if (allocation[i][j] > 0)
            {
                hasResources = true;
                break;
            }
        }

        finish[i] = !hasResources;
    }

    bool found;

    do
    {
        found = false;

        for (int i = 0; i < n; i++)
        {
            if (finish[i])
                continue;

            bool canFinish = true;

            for (int j = 0; j < m; j++)
            {
                if (request[i][j] > work[j])
                {
                    canFinish = false;
                    break;
                }
            }

            if (canFinish)
            {
                for (int j = 0; j < m; j++)
                {
                    work[j] += allocation[i][j];
                }

                finish[i] = true;
                found = true;
            }
        }

    } while (found);

    vector<int> deadlocked;

    for (int i = 0; i < n; i++)
    {
        if (!finish[i])
            deadlocked.push_back(i);
    }

    return deadlocked;
}

int main()
{
    // Banker's Algorithm test data
    Matrix allocation = {
        {0, 1, 0},
        {2, 0, 0},
        {3, 0, 2},
        {2, 1, 1},
        {0, 0, 2}
    };

    Matrix maximum = {
        {7, 5, 3},
        {3, 2, 2},
        {9, 0, 2},
        {2, 2, 2},
        {4, 3, 3}
    };

    vector<int> available = {3, 3, 2};

    vector<int> safeSequence;

    cout << "\n===== BANKER'S SAFETY ALGORITHM =====\n";

    auto start1 = chrono::high_resolution_clock::now();

    bool safe = bankersSafety(
        allocation, maximum, available, safeSequence
    );

    auto end1 = chrono::high_resolution_clock::now();

    auto time1 =
        chrono::duration_cast<chrono::microseconds>(
            end1 - start1
        ).count();

    if (safe)
    {
        cout << "System State: SAFE\n";
        cout << "Safe Sequence: ";

        for (int p : safeSequence)
            cout << "P" << p << " ";

        cout << endl;
    }
    else
    {
        cout << "System State: UNSAFE\n";
        cout << "No safe sequence exists.\n";
    }

    cout << "Execution Time: " << time1 << " microseconds\n";

    // Separate deadlock detection test scenario
    Matrix detectionAllocation = allocation;

    Matrix request = {
        {0, 0, 1},
        {1, 0, 2},
        {0, 0, 2},
        {0, 1, 1},
        {0, 0, 2}
    };

    vector<int> detectionAvailable = {0, 0, 0};

    cout << "\n===== DEADLOCK DETECTION =====\n";

    auto start2 = chrono::high_resolution_clock::now();

    vector<int> deadlocked = detectDeadlock(
        detectionAllocation,
        request,
        detectionAvailable
    );

    auto end2 = chrono::high_resolution_clock::now();

    auto time2 =
        chrono::duration_cast<chrono::microseconds>(
            end2 - start2
        ).count();

    if (deadlocked.empty())
    {
        cout << "Deadlock Status: NO DEADLOCK\n";
    }
    else
    {
        cout << "Deadlock Status: DEADLOCK DETECTED\n";
        cout << "Blocked Processes: ";

        for (int p : deadlocked)
            cout << "P" << p << " ";

        cout << endl;
    }

    cout << "Execution Time: " << time2 << " microseconds\n";

    cout << "\n===== COMPARISON =====\n";
    cout << "Banker's Algorithm: "
         << (safe ? "SAFE" : "UNSAFE") << endl;

    cout << "Deadlock Detection: "
         << (deadlocked.empty() ? "NO DEADLOCK" : "DEADLOCK")
         << endl;

    return 0;
}
