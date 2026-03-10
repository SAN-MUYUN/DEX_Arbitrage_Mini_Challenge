#include "parser.hpp"

#include <fstream>
#include <stdexcept>
#include <utility>

#include "nlohmann/json.hpp"

using json = nlohmann::json;

namespace {

long double pow10Int(int decimals) {
    long double value = 1.0L;
    for (int i = 0; i < decimals; ++i) {
        value *= 10.0L;
    }
    return value;
}

bool containsDecimalOrExponent(const std::string& s) {
    return s.find('.') != std::string::npos || s.find('e') != std::string::npos || s.find('E') != std::string::npos;
}

long double parseLongDoubleField(const json& j, const std::string& key) {
    if (!j.contains(key)) {
        throw std::runtime_error("Missing required field: " + key);
    }

    const json& v = j.at(key);
    if (v.is_string()) {
        return std::stold(v.get<std::string>());
    }
    if (v.is_number_float()) {
        return static_cast<long double>(v.get<double>());
    }
    if (v.is_number_integer()) {
        return static_cast<long double>(v.get<long long>());
    }
    if (v.is_number_unsigned()) {
        return static_cast<long double>(v.get<unsigned long long>());
    }

    throw std::runtime_error("Field is not numeric: " + key);
}

int parseIntField(const json& j, const std::string& key) {
    if (!j.contains(key)) {
        throw std::runtime_error("Missing required field: " + key);
    }

    const json& v = j.at(key);
    if (v.is_string()) {
        return std::stoi(v.get<std::string>());
    }
    if (v.is_number_integer()) {
        return v.get<int>();
    }
    if (v.is_number_unsigned()) {
        return static_cast<int>(v.get<unsigned int>());
    }

    throw std::runtime_error("Field is not integer-like: " + key);
}

long double parseAndNormalizeReserve(const json& j, const std::string& key, int decimals) {
    if (!j.contains(key)) {
        throw std::runtime_error("Missing required field: " + key);
    }

    const json& v = j.at(key);

    if (v.is_string()) {
        const std::string s = v.get<std::string>();
        const long double parsed = std::stold(s);
        if (containsDecimalOrExponent(s)) {
            return parsed;
        }
        return parsed / pow10Int(decimals);
    }

    if (v.is_number_float()) {
        return static_cast<long double>(v.get<double>());
    }

    if (v.is_number_integer()) {
        return static_cast<long double>(v.get<long long>()) / pow10Int(decimals);
    }

    if (v.is_number_unsigned()) {
        return static_cast<long double>(v.get<unsigned long long>()) / pow10Int(decimals);
    }

    throw std::runtime_error("Reserve field is not numeric: " + key);
}

long double parsePoolFee(const json& poolJson, long double defaultFee) {
    if (poolJson.contains("fee")) {
        return parseLongDoubleField(poolJson, "fee");
    }
    if (poolJson.contains("swapFee")) {
        return parseLongDoubleField(poolJson, "swapFee");
    }
    return defaultFee;
}

TokenInfo parseToken(const json& tokenJson, const std::string& tokenLabel) {
    TokenInfo token;

    if (!tokenJson.contains("id") || !tokenJson.at("id").is_string()) {
        throw std::runtime_error("Missing token id for " + tokenLabel);
    }
    token.id = tokenJson.at("id").get<std::string>();
    token.decimals = parseIntField(tokenJson, "decimals");

    return token;
}

}  // namespace

std::vector<V2Pool> loadPoolsFromJson(const std::string& filePath, long double defaultFee) {
    std::ifstream in(filePath);
    if (!in) {
        throw std::runtime_error("Failed to open file: " + filePath);
    }

    json root;
    in >> root;

    if (!root.is_array()) {
        throw std::runtime_error("Expected top-level JSON array in: " + filePath);
    }

    std::vector<V2Pool> pools;
    pools.reserve(root.size());

    for (const auto& poolJson : root) {
        if (!poolJson.is_object()) {
            continue;
        }

        V2Pool pool;

        if (!poolJson.contains("id") || !poolJson.at("id").is_string()) {
            throw std::runtime_error("Pool is missing string field 'id'.");
        }
        if (!poolJson.contains("token0") || !poolJson.contains("token1")) {
            throw std::runtime_error("Pool is missing token0/token1.");
        }

        pool.id = poolJson.at("id").get<std::string>();
        pool.token0 = parseToken(poolJson.at("token0"), "token0");
        pool.token1 = parseToken(poolJson.at("token1"), "token1");

        pool.reserve0 = parseAndNormalizeReserve(poolJson, "reserve0", pool.token0.decimals);
        pool.reserve1 = parseAndNormalizeReserve(poolJson, "reserve1", pool.token1.decimals);

        pool.fee = parsePoolFee(poolJson, defaultFee);

        if (pool.reserve0 <= 0.0L || pool.reserve1 <= 0.0L) {
            continue;
        }
        if (pool.fee < 0.0L || pool.fee >= 1.0L) {
            pool.fee = defaultFee;
        }

        pools.push_back(std::move(pool));
    }

    return pools;
}
