#include "cycle_search.hpp"

#include <algorithm>
#include <functional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {

struct IndexedEdge {
    int from = -1;
    int to = -1;
    const SwapEdge* edge = nullptr;
};

std::string buildCanonicalCycleKey(const std::vector<std::string>& tokenPath, const std::vector<std::string>& poolPath) {
    const std::size_t k = poolPath.size();
    if (k == 0 || tokenPath.size() != k + 1) {
        return {};
    }

    std::string best;
    best.reserve(k * 80);
    bool hasBest = false;

    for (std::size_t shift = 0; shift < k; ++shift) {
        std::string candidate;
        candidate.reserve(k * 80);

        for (std::size_t i = 0; i < k; ++i) {
            if (i > 0) {
                candidate.push_back('>');
            }
            candidate += tokenPath[(shift + i) % k];
        }

        candidate += "|";

        for (std::size_t i = 0; i < k; ++i) {
            if (i > 0) {
                candidate.push_back('>');
            }
            candidate += poolPath[(shift + i) % k];
        }

        if (!hasBest || candidate < best) {
            best = std::move(candidate);
            hasBest = true;
        }
    }

    return best;
}

}  // namespace

std::vector<CycleOpportunity> findCyclesSimple(const std::vector<SwapEdge>& edges, int maxCycleLen, std::size_t maxCycles) {
    if (maxCycleLen < 2) {
        throw std::invalid_argument("maxCycleLen must be >= 2");
    }
    if (edges.empty() || maxCycles == 0) {
        return {};
    }

    std::unordered_map<std::string, int> tokenToId;
    tokenToId.reserve(edges.size() * 2);
    std::vector<std::string> idToToken;
    idToToken.reserve(edges.size() * 2);

    auto getTokenId = [&](const std::string& token) -> int {
        const auto it = tokenToId.find(token);
        if (it != tokenToId.end()) {
            return it->second;
        }
        const int id = static_cast<int>(idToToken.size());
        tokenToId.emplace(token, id);
        idToToken.push_back(token);
        return id;
    };

    std::vector<IndexedEdge> indexedEdges;
    indexedEdges.reserve(edges.size());

    for (const SwapEdge& e : edges) {
        if (e.fromToken.empty() || e.toToken.empty()) {
            continue;
        }
        const int u = getTokenId(e.fromToken);
        const int v = getTokenId(e.toToken);
        indexedEdges.push_back(IndexedEdge{u, v, &e});
    }

    const int n = static_cast<int>(idToToken.size());
    if (n == 0 || indexedEdges.empty()) {
        return {};
    }

    std::vector<std::vector<int>> outEdges(static_cast<std::size_t>(n));
    std::vector<int> indegree(static_cast<std::size_t>(n), 0);
    std::vector<int> outdegree(static_cast<std::size_t>(n), 0);

    for (int edgeId = 0; edgeId < static_cast<int>(indexedEdges.size()); ++edgeId) {
        const IndexedEdge& ie = indexedEdges[edgeId];
        outEdges[static_cast<std::size_t>(ie.from)].push_back(edgeId);
        ++outdegree[static_cast<std::size_t>(ie.from)];
        ++indegree[static_cast<std::size_t>(ie.to)];
    }

    std::vector<CycleOpportunity> cycles;
    cycles.reserve(std::min<std::size_t>(maxCycles, 4096));
    std::unordered_set<std::string> seen;
    seen.reserve(maxCycles * 2);

    std::vector<int> pathNodes;
    std::vector<int> pathEdgeIds;
    std::vector<char> visited(static_cast<std::size_t>(n), 0);

    std::function<void(int, int)> dfs = [&](int start, int current) {
        if (cycles.size() >= maxCycles) {
            return;
        }

        const std::vector<int>& outgoing = outEdges[static_cast<std::size_t>(current)];
        for (const int edgeId : outgoing) {
            const IndexedEdge& ie = indexedEdges[edgeId];
            const int next = ie.to;

            if (next == start) {
                const int cycleLen = static_cast<int>(pathEdgeIds.size()) + 1;
                if (cycleLen >= 2 && cycleLen <= maxCycleLen) {
                    std::vector<std::string> tokenCycle;
                    tokenCycle.reserve(pathNodes.size() + 1);
                    for (const int nodeId : pathNodes) {
                        tokenCycle.push_back(idToToken[static_cast<std::size_t>(nodeId)]);
                    }
                    tokenCycle.push_back(idToToken[static_cast<std::size_t>(start)]);

                    std::vector<std::string> poolCycle;
                    poolCycle.reserve(pathEdgeIds.size() + 1);
                    for (const int pathEdgeId : pathEdgeIds) {
                        poolCycle.push_back(indexedEdges[pathEdgeId].edge->poolId);
                    }
                    poolCycle.push_back(ie.edge->poolId);

                    const std::string key = buildCanonicalCycleKey(tokenCycle, poolCycle);
                    if (!key.empty() && seen.insert(key).second) {
                        CycleOpportunity opp;
                        opp.tokenPath = std::move(tokenCycle);
                        opp.poolPath = std::move(poolCycle);
                        cycles.push_back(std::move(opp));
                        if (cycles.size() >= maxCycles) {
                            return;
                        }
                    }
                }
                continue;
            }

            if (visited[static_cast<std::size_t>(next)] != 0) {
                continue;
            }

            // One edge would be added now. If this already reaches max length, we cannot extend further.
            if (static_cast<int>(pathEdgeIds.size()) + 1 >= maxCycleLen) {
                continue;
            }

            visited[static_cast<std::size_t>(next)] = 1;
            pathNodes.push_back(next);
            pathEdgeIds.push_back(edgeId);

            dfs(start, next);

            pathEdgeIds.pop_back();
            pathNodes.pop_back();
            visited[static_cast<std::size_t>(next)] = 0;

            if (cycles.size() >= maxCycles) {
                return;
            }
        }
    };

    for (int start = 0; start < n; ++start) {
        if (cycles.size() >= maxCycles) {
            break;
        }
        if (indegree[static_cast<std::size_t>(start)] == 0 || outdegree[static_cast<std::size_t>(start)] == 0) {
            continue;
        }

        std::fill(visited.begin(), visited.end(), 0);
        pathNodes.clear();
        pathEdgeIds.clear();

        visited[static_cast<std::size_t>(start)] = 1;
        pathNodes.push_back(start);

        dfs(start, start);
    }

    return cycles;
}
