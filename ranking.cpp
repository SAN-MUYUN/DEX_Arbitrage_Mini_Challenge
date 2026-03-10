#include "ranking.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "amm.hpp"

namespace {

std::string makeEdgeKey(const std::string& poolId, const std::string& fromToken, const std::string& toToken) {
    return poolId + "|" + fromToken + "|" + toToken;
}

std::string joinPath(const std::vector<std::string>& parts) {
    std::ostringstream oss;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) {
            oss << " -> ";
        }
        oss << parts[i];
    }
    return oss.str();
}

bool buildCycleEdgePath(
    const CycleOpportunity& cycle,
    const std::unordered_map<std::string, const SwapEdge*>& edgeByKey,
    std::vector<const SwapEdge*>& edgePath
) {
    edgePath.clear();

    if (cycle.tokenPath.size() < 3 || cycle.poolPath.empty() || cycle.tokenPath.size() != cycle.poolPath.size() + 1) {
        return false;
    }

    edgePath.reserve(cycle.poolPath.size());
    for (std::size_t i = 0; i < cycle.poolPath.size(); ++i) {
        const std::string& poolId = cycle.poolPath[i];
        const std::string& from = cycle.tokenPath[i];
        const std::string& to = cycle.tokenPath[i + 1];

        const auto it = edgeByKey.find(makeEdgeKey(poolId, from, to));
        if (it == edgeByKey.end()) {
            return false;
        }
        edgePath.push_back(it->second);
    }

    return true;
}

long double simulateCycleOutput(const std::vector<const SwapEdge*>& edgePath, long double inputAmount) {
    long double amount = inputAmount;
    for (const SwapEdge* edge : edgePath) {
        amount = simulateSwapOut(amount, edge->reserveIn, edge->reserveOut, edge->fee);
        if (amount <= 0.0L) {
            return 0.0L;
        }
    }
    return amount;
}

}  // namespace

std::vector<CycleOpportunity> evaluateAndRankCycles(
    const std::vector<CycleOpportunity>& cycles,
    const std::vector<SwapEdge>& edges
) {
    if (cycles.empty() || edges.empty()) {
        return {};
    }

    std::unordered_map<std::string, const SwapEdge*> edgeByKey;
    edgeByKey.reserve(edges.size() * 2);
    for (const SwapEdge& edge : edges) {
        edgeByKey.emplace(makeEdgeKey(edge.poolId, edge.fromToken, edge.toToken), &edge);
    }

    const std::vector<long double> inputFractions = {
        0.0001L,
        0.0003L,
        0.001L,
        0.003L,
        0.01L,
        0.02L
    };

    std::vector<CycleOpportunity> profitable;
    profitable.reserve(cycles.size());

    std::vector<const SwapEdge*> edgePath;

    for (const CycleOpportunity& cycle : cycles) {
        if (!buildCycleEdgePath(cycle, edgeByKey, edgePath)) {
            continue;
        }

        long double bottleneckReserve = std::numeric_limits<long double>::infinity();
        for (const SwapEdge* edge : edgePath) {
            if (edge->reserveIn <= 0.0L) {
                bottleneckReserve = 0.0L;
                break;
            }
            bottleneckReserve = std::min(bottleneckReserve, edge->reserveIn);
        }

        if (!std::isfinite(static_cast<double>(bottleneckReserve)) || bottleneckReserve <= 0.0L) {
            continue;
        }

        long double bestInput = 0.0L;
        long double bestOutput = 0.0L;
        long double bestProfit = 0.0L;

        for (const long double frac : inputFractions) {
            const long double inputAmount = bottleneckReserve * frac;
            if (inputAmount <= 0.0L) {
                continue;
            }

            const long double outputAmount = simulateCycleOutput(edgePath, inputAmount);
            if (outputAmount <= 0.0L) {
                continue;
            }

            const long double profit = outputAmount - inputAmount;
            if (profit > bestProfit) {
                bestProfit = profit;
                bestInput = inputAmount;
                bestOutput = outputAmount;
            }
        }

        if (bestProfit <= 0.0L || bestInput <= 0.0L) {
            continue;
        }

        CycleOpportunity scored = cycle;
        scored.inputAmount = bestInput;
        scored.outputAmount = bestOutput;
        scored.profit = bestProfit;
        scored.profitPct = bestProfit / bestInput;
        scored.reserveUsage = bestInput / bottleneckReserve;
        profitable.push_back(std::move(scored));
    }

    std::sort(profitable.begin(), profitable.end(), [](const CycleOpportunity& a, const CycleOpportunity& b) {
        if (a.profit != b.profit) {
            return a.profit > b.profit;
        }
        if (a.profitPct != b.profitPct) {
            return a.profitPct > b.profitPct;
        }
        if (a.reserveUsage != b.reserveUsage) {
            return a.reserveUsage < b.reserveUsage;
        }
        return a.poolPath.size() < b.poolPath.size();
    });

    return profitable;
}

void printTopOpportunities(const std::vector<CycleOpportunity>& opportunities, std::size_t topN) {
    if (opportunities.empty()) {
        std::cout << "No profitable cycles found under current heuristic.\n";
        return;
    }

    const std::size_t limit = std::min(topN, opportunities.size());
    std::cout << std::fixed << std::setprecision(18);

    for (std::size_t i = 0; i < limit; ++i) {
        const CycleOpportunity& opp = opportunities[i];

        std::cout << "Rank: " << (i + 1) << "\n"
                  << "Start token: " << (opp.tokenPath.empty() ? std::string("N/A") : opp.tokenPath.front()) << "\n"
                  << "Token path: " << joinPath(opp.tokenPath) << "\n"
                  << "Pool IDs: " << joinPath(opp.poolPath) << "\n"
                  << "Suggested input amount: " << opp.inputAmount << "\n"
                  << "Final output amount: " << opp.outputAmount << "\n"
                  << "Profit: " << opp.profit << "\n"
                  << "Profit percentage: " << (opp.profitPct * 100.0L) << "%\n"
                  << "\n";
    }
}
