#pragma once
#include <map>
#include <vector>
#include "types.h"
struct Level{
    int64_t price;
    int64_t size;
};
class OrderBook {

public:
    OrderBook() = default;
    void apply_update(const OBUpdate& update);
    std::vector<Level> top_bids(size_t n) const;
    std::vector<Level> top_asks(size_t n) const;
    void clear();

private:
    std::map<int64_t, int64_t, std::greater<int64_t>> bids_; // highest first
    std::map<int64_t, int64_t, std::less<int64_t>> asks_;     // lowest
};
