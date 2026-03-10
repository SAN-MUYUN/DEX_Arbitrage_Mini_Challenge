#include "amm.hpp"

#include <cmath>

long double simulateSwapOut(long double amountIn, long double reserveIn, long double reserveOut, long double fee) {
    if (amountIn <= 0.0L || reserveIn <= 0.0L || reserveOut <= 0.0L) {
        return 0.0L;
    }
    if (fee < 0.0L || fee >= 1.0L) {
        return 0.0L;
    }

    const long double amountInWithFee = amountIn * (1.0L - fee);
    if (amountInWithFee <= 0.0L) {
        return 0.0L;
    }

    const long double denominator = reserveIn + amountInWithFee;
    if (denominator <= 0.0L) {
        return 0.0L;
    }

    const long double amountOut = (amountInWithFee * reserveOut) / denominator;
    if (!std::isfinite(amountOut) || amountOut <= 0.0L || amountOut >= reserveOut) {
        return 0.0L;
    }

    return amountOut;
}
