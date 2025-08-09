#pragma once

#include "orderbook.h"
#include <httplib.h>
#include <thread>
#include <memory>
#include <atomic>
#include <mutex>
#include <map>
#include <functional>

// Callback type for requesting new symbol subscriptions
using SymbolSubscriptionCallback = std::function<void(const std::string& symbol)>;
using SymbolUnsubscriptionCallback = std::function<void(const std::string& symbol)>;

class HttpServer {
public:
    HttpServer(int port = 8080);
    ~HttpServer();
    
    void start();
    void stop();
    
    // Update the orderbook data that the server will serve
    void update_orderbook(const std::string& symbol, const OrderBook& orderbook);
    
    // Set callbacks for dynamic subscription management
    void set_subscription_callbacks(SymbolSubscriptionCallback on_subscribe, 
                                   SymbolUnsubscriptionCallback on_unsubscribe);
    
    // Get list of currently active symbols
    std::vector<std::string> get_active_symbols() const;
    
private:
    void setup_routes();
    std::string orderbook_to_json(const std::string& symbol, const OrderBook& orderbook);
    std::string format_price(int64_t price_cents);
    std::string format_size(int64_t size_micros);
    
    httplib::Server server_;
    std::thread server_thread_;
    std::atomic<bool> running_;
    int port_;
    
    // Thread-safe storage for orderbook data
    mutable std::mutex data_mutex_;
    std::map<std::string, std::shared_ptr<OrderBook>> orderbooks_;
    
    // Callbacks for dynamic subscription management
    SymbolSubscriptionCallback on_subscribe_;
    SymbolUnsubscriptionCallback on_unsubscribe_;
};
