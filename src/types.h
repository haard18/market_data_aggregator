#pragma once
#include <cstdint>
#include <string>

enum class Side { Bid, Ask };

struct OBUpdate {
    int64_t price;
    int64_t size;
    Side side;
    std::string exchange;
};
