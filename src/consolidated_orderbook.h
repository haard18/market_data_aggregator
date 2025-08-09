#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include "orderbook.h"

class ConsolidatedOrderBook {
public:
    void add_exchange(const std::string& name, OrderBook* ob) {
        books_[name] = ob;
    }

    Level best_bid() const {
        Level best{0, 0};
        for (const auto& [name, ob] : books_) {
            auto bids = ob->top_bids(1);
            if (!bids.empty() && bids[0].price > best.price) {
                best = bids[0];
            }
        }
        return best;
    }

    Level best_ask() const {
        Level best{0, 0};
        bool first = true;
        for (const auto& [name, ob] : books_) {
            auto asks = ob->top_asks(1);
            if (!asks.empty() && (first || asks[0].price < best.price)) {
                best = asks[0];
                first = false;
            }
        }
        return best;
    }

private:
    std::unordered_map<std::string, OrderBook*> books_;
};
