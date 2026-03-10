#pragma once

#include <string>
#include <vector>

#include "models.hpp"

std::vector<V2Pool> loadPoolsFromJson(const std::string& filePath, long double defaultFee = 0.003L);
