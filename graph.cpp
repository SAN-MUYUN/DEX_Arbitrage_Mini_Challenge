#include "graph.hpp"

#include <utility>

std::vector<SwapEdge> buildDirectedEdges(const std::vector<V2Pool>& pools) {
    std::vector<SwapEdge> edges;
    edges.reserve(pools.size() * 2);

    for (const V2Pool& pool : pools) {
        if (pool.token0.id.empty() || pool.token1.id.empty()) {
            continue;
        }
        if (pool.token0.id == pool.token1.id) {
            continue;
        }
        if (pool.reserve0 <= 0.0L || pool.reserve1 <= 0.0L) {
            continue;
        }

        SwapEdge edge01;
        edge01.poolId = pool.id;
        edge01.fromToken = pool.token0.id;
        edge01.toToken = pool.token1.id;
        edge01.reserveIn = pool.reserve0;
        edge01.reserveOut = pool.reserve1;
        edge01.fee = pool.fee;
        edges.push_back(std::move(edge01));

        SwapEdge edge10;
        edge10.poolId = pool.id;
        edge10.fromToken = pool.token1.id;
        edge10.toToken = pool.token0.id;
        edge10.reserveIn = pool.reserve1;
        edge10.reserveOut = pool.reserve0;
        edge10.fee = pool.fee;
        edges.push_back(std::move(edge10));
    }

    return edges;
}
