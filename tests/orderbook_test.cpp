#include <cassert>
#include <iostream>
#include "orderbook.h"
#include "types.h"

void test_orderbook_basic() {
    OrderBook ob;

    // Add some bids
    ob.apply_update({10000, 1'000000, Side::Bid, "Binance"}); // 1.0 BTC @ 10000
    ob.apply_update({10050, 2'000000, Side::Bid, "Binance"}); // 2.0 BTC @ 10050
    ob.apply_update({9950, 0'500000, Side::Bid, "Binance"});  // 0.5 BTC @ 9950

    // Add some asks
    ob.apply_update({10100, 1'500000, Side::Ask, "Binance"}); // 1.5 BTC @ 10100
    ob.apply_update({10150, 2'500000, Side::Ask, "Binance"}); // 2.5 BTC @ 10150
    ob.apply_update({10200, 3'000000, Side::Ask, "Binance"}); // 3.0 BTC @ 10200

    // Check top bid
    auto bids = ob.top_bids(1);
    assert(bids.size() == 1);
    assert(bids[0].price == 10050);
    assert(bids[0].size == 2'000000);

    // Check top ask
    auto asks = ob.top_asks(1);
    assert(asks.size() == 1);
    assert(asks[0].price == 10100);
    assert(asks[0].size == 1'500000);

    // Update a level
    ob.apply_update({10050, 1'000000, Side::Bid, "Binance"}); // reduce to 1.0 BTC
    bids = ob.top_bids(1);
    assert(bids[0].size == 1'000000);

    // Remove a level
    ob.apply_update({10100, 0, Side::Ask, "Binance"});
    asks = ob.top_asks(1);
    assert(asks[0].price == 10150);

    std::cout << "All OrderBook tests passed!\n";
}

int main() {
    test_orderbook_basic();
    return 0;
}
