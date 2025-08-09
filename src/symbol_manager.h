#pragma once

#include "exchanges/binance_adapter.h"
#include "orderbook.h"
#include "http_server.h"
#include <map>
#include <memory>
#include <mutex>
#include <string>

class SymbolManager {
public:
    SymbolManager(HttpServer& http_server);
    ~SymbolManager();
    
    // Subscribe to a new symbol
    bool subscribe_to_symbol(const std::string& symbol);
    
    // Unsubscribe from a symbol
    bool unsubscribe_from_symbol(const std::string& symbol);
    
    // Get list of active symbols
    std::vector<std::string> get_active_symbols() const;
    
    // Get orderbook for a symbol
    std::shared_ptr<OrderBook> get_orderbook(const std::string& symbol) const;
    
    // Start all active connections
    void start_all();
    
    // Stop all connections
    void stop_all();
    
private:
    struct SymbolData {
        std::unique_ptr<BinanceConnector> connector;
        std::shared_ptr<OrderBook> orderbook;
        bool active;
    };
    
    mutable std::mutex symbols_mutex_;
    std::map<std::string, std::unique_ptr<SymbolData>> symbols_;
    HttpServer& http_server_;
    
    // Convert API symbol format to Binance format
    std::string to_binance_symbol(const std::string& api_symbol);
    std::string to_api_symbol(const std::string& binance_symbol);
};
