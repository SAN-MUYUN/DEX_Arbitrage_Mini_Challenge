#include <exception>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "cycle_search.hpp"
#include "graph.hpp"
#include "parser.hpp"
#include "ranking.hpp"

int main() {
    const std::string inputPath = "v2pools.json";
    const int maxCycleLen = 4;
    const std::size_t maxCycles = 10000;

    try {
        const std::vector<V2Pool> pools = loadPoolsFromJson(inputPath, 0.003L);
        const std::vector<SwapEdge> edges = buildDirectedEdges(pools);
        const std::vector<CycleOpportunity> cycles = findCyclesSimple(edges, maxCycleLen, maxCycles);
        const std::vector<CycleOpportunity> ranked = evaluateAndRankCycles(cycles, edges);

        std::cout << std::fixed << std::setprecision(18)
                  << "Loaded pools: " << pools.size() << "\n"
                  << "Directed edges: " << edges.size() << "\n"
                  << "Detected cycles (len<= " << maxCycleLen << "): " << cycles.size() << "\n"
                  << "Profitable cycles: " << ranked.size() << "\n\n";

        printTopOpportunities(ranked, 10);
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
