#pragma once

#include <cstddef>
#include <vector>

#include "models.hpp"

std::vector<CycleOpportunity> evaluateAndRankCycles(
    const std::vector<CycleOpportunity>& cycles,
    const std::vector<SwapEdge>& edges
);

void printTopOpportunities(const std::vector<CycleOpportunity>& opportunities, std::size_t topN = 10);
