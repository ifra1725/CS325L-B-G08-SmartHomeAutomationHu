#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <vector>

int fifoFaults(const std::vector<int>& pages, int frames)
{
    if (frames <= 0)
        return -1;

    std::vector<int> memory;
    int faults = 0;

    for (int page : pages)
    {
        if (std::find(memory.begin(), memory.end(), page) != memory.end())
            continue;

        ++faults;
        if (static_cast<int>(memory.size()) == frames)
            memory.erase(memory.begin()); // Remove oldest loaded page.

        memory.push_back(page);
    }
    return faults;
}

int lruFaults(const std::vector<int>& pages, int frames)
{
    if (frames <= 0)
        return -1;

    std::vector<int> memory;
    int faults = 0;

    for (int page : pages)
    {
        auto found = std::find(memory.begin(), memory.end(), page);
        if (found != memory.end())
        {
            memory.erase(found); // Move recently accessed page to the end.
        }
        else
        {
            ++faults;
            if (static_cast<int>(memory.size()) == frames)
                memory.erase(memory.begin()); // Remove least recently used page.
        }
        memory.push_back(page);
    }
    return faults;
}

struct Result
{
    int references;
    int fifo;
    int lru;
};

// Create a graph with reference count on X and page faults on Y.
bool saveGraph(const std::vector<Result>& results)
{
    std::ofstream graph("m6_graph.svg");
    if (!graph)
        return false;

    graph << "<svg xmlns='http://www.w3.org/2000/svg' width='760' height='460'"
             " viewBox='0 0 760 460' font-family='Arial,sans-serif'>\n"
          << "<rect width='760' height='460' fill='white'/>\n"
          << "<text x='380' y='28' text-anchor='middle' font-size='23' font-weight='bold'>FIFO vs LRU Page Replacement</text>\n"
          << "<text x='380' y='50' text-anchor='middle' font-size='13' fill='#475569'>3 memory frames | Same simulated rule-page reference sequence</text>\n"
          << "<rect x='285' y='66' width='14' height='14' fill='#2563eb'/>"
          << "<text x='306' y='78' font-size='13'>FIFO</text>\n"
          << "<rect x='375' y='66' width='14' height='14' fill='#0d9488'/>"
          << "<text x='396' y='78' font-size='13'>LRU</text>\n";

    const int left = 80, bottom = 380, height = 270;
    const int maxFaults = results.back().references;

    for (int tick = 0; tick <= maxFaults; tick += 10)
    {
        double y = bottom - height * tick / static_cast<double>(maxFaults);
        graph << "<line x1='" << left << "' y1='" << y
              << "' x2='730' y2='" << y << "' stroke='#e2e8f0'/>\n"
              << "<text x='68' y='" << y + 4
              << "' text-anchor='end' font-size='12'>" << tick << "</text>\n";
    }
    graph << "<path d='M80 110V380H730' fill='none' stroke='#334155' stroke-width='1.5'/>\n"
          << "<text x='405' y='440' text-anchor='middle' font-size='15'>Number of page references</text>\n"
          << "<text transform='translate(20 245) rotate(-90)' text-anchor='middle' font-size='15'>Page faults</text>\n";

    for (size_t i = 0; i < results.size(); ++i)
    {
        int x = left + 65 + static_cast<int>(i) * 130;
        const Result& r = results[i];
        int values[] = {r.fifo, r.lru};
        const char* colors[] = {"#2563eb", "#0d9488"};

        for (int j = 0; j < 2; ++j)
        {
            int barX = x - 38 + j * 42;
            double barHeight = height * values[j] / static_cast<double>(maxFaults);
            graph << "<rect x='" << barX << "' y='" << bottom - barHeight
                  << "' width='34' height='" << barHeight
                  << "' fill='" << colors[j] << "'/>\n"
                  << "<text x='" << barX + 17 << "' y='" << bottom - barHeight - 5
                  << "' text-anchor='middle' font-size='12'>" << values[j] << "</text>\n";
        }
        graph << "<text x='" << x << "' y='403' text-anchor='middle' font-size='13'>"
              << r.references << "</text>\n";
    }
    graph << "</svg>\n";
    graph.close();
    return static_cast<bool>(graph);
}

int main()
{
    const int frames = 3;
    // Fixed simulated rule-page access pattern (not actual Linux memory).
    const std::vector<int> pattern{1, 2, 3, 1, 4, 1, 2, 5, 1, 2, 3, 4};
    std::vector<int> pages;
    std::vector<Result> results;
    std::ofstream csv("m6_results.csv");

    if (!csv)
    {
        std::cerr << "Could not create the CSV file.\n";
        return 1;
    }

    csv << "References,FIFO Faults,LRU Faults\n";
    std::cout << "M6: FIFO vs LRU (3 frames)\n\n"
              << std::setw(12) << "References" << std::setw(14) << "FIFO Faults"
              << std::setw(14) << "LRU Faults" << '\n';

    for (int round = 1; round <= 5; ++round)
    {
        pages.insert(pages.end(), pattern.begin(), pattern.end());
        Result r{static_cast<int>(pages.size()), fifoFaults(pages, frames),
                 lruFaults(pages, frames)};
        results.push_back(r);
        std::cout << std::setw(12) << r.references << std::setw(14) << r.fifo
                  << std::setw(14) << r.lru << '\n';
        csv << r.references << ',' << r.fifo << ',' << r.lru << '\n';
    }

    csv.close();
    if (!csv || !saveGraph(results))
    {
        std::cerr << "Could not save experiment results.\n";
        return 1;
    }

    std::cout << "\nSaved: m6_results.csv and m6_graph.svg\n";
    return 0;
}
