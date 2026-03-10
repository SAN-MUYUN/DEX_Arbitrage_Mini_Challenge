#pragma once

#include <cstddef>
#include <vector>

#include "models.hpp"

std::vector<CycleOpportunity> findCyclesSimple(
    const std::vector<SwapEdge>& edges,
    int maxCycleLen = 4,
    std::size_t maxCycles = 10000
);
