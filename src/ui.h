#pragma once
#include "types.h"
#include "orderbook.h"
#include <vector>
#include <string>
#include <iostream>
#include <iomanip>

class MarketUI {
public:
    MarketUI();
    ~MarketUI();
    
    // Display order book with enhanced formatting
    void display_orderbook(const std::string& symbol, 
                          const std::vector<Level>& bids, 
                          const std::vector<Level>& asks);
    
    // Display market statistics
    void display_stats(const std::string& symbol, double spread, double mid_price, 
                      int64_t total_bid_volume, int64_t total_ask_volume);
    
    // Clear screen for better display
    void clear_screen();
    
    // Display header/banner
    void display_header(const std::string& symbol);
    
private:
    // Format price to USD
    std::string format_price(int64_t price_cents);
    
    // Format size/volume
    std::string format_size(int64_t size_micros);
    
    // Color codes for terminal output
    static const std::string RED;
    static const std::string GREEN;
    static const std::string BLUE;
    static const std::string YELLOW;
    static const std::string CYAN;
    static const std::string RESET;
    static const std::string BOLD;
    
    int update_count_;
};
