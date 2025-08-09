#include "orderbook.h"
void OrderBook::apply_update(const OBUpdate& update) {
    if (update.side == Side::Bid) {
        if (update.size == 0) {
            bids_.erase(update.price);
        } else {
            bids_[update.price] = update.size;
        }
    } else { // Side::Ask
        if (update.size == 0) {
            asks_.erase(update.price);
        } else {
            asks_[update.price] = update.size;
        }
    }
}

std::vector<Level> OrderBook::top_bids(size_t n) const {
	std::vector<Level> result;
	result.reserve(n);
	size_t count = 0;
	for (const auto& [price, size] : bids_) {
		result.push_back(Level{price, size});
		if (++count >= n) break;
	}
	return result;
}
std::vector<Level> OrderBook::top_asks(size_t n) const {
	std::vector<Level> result;
	result.reserve(n);

	size_t count = 0;
	for (const auto& [price, size] : asks_) {
		result.push_back(Level{price, size});
		if (++count >= n) break;
	}
	return result;
}
void OrderBook::clear() {
	bids_.clear();
	asks_.clear();
}
