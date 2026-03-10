#pragma once

#include <string>
#include <vector>

struct TokenInfo {
    std::string id;
    int decimals = 18;
};

struct V2Pool {
    std::string id;
    TokenInfo token0;
    TokenInfo token1;
    long double reserve0 = 0.0L;
    long double reserve1 = 0.0L;
    long double fee = 0.003L;
};

struct SwapEdge {
    std::string poolId;
    std::string fromToken;
    std::string toToken;
    long double reserveIn = 0.0L;
    long double reserveOut = 0.0L;
    long double fee = 0.003L;
};

struct CycleOpportunity {
    std::vector<std::string> tokenPath;
    std::vector<std::string> poolPath;
    long double inputAmount = 0.0L;
    long double outputAmount = 0.0L;
    long double profit = 0.0L;
    long double profitPct = 0.0L;
    long double reserveUsage = 0.0L;
};
