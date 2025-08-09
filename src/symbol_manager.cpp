#include "symbol_manager.h"
#include <iostream>
#include <algorithm>
#include <cctype>

SymbolManager::SymbolManager(HttpServer& http_server) : http_server_(http_server) {
    // Set up callbacks for HTTP server
    http_server_.set_subscription_callbacks(
        [this](const std::string& symbol) {
            subscribe_to_symbol(symbol);
        },
        [this](const std::string& symbol) {
            unsubscribe_from_symbol(symbol);
        }
    );
}

SymbolManager::~SymbolManager() {
    stop_all();
}

bool SymbolManager::subscribe_to_symbol(const std::string& symbol) {
    std::lock_guard<std::mutex> lock(symbols_mutex_);
    
    // Check if already subscribed
    if (symbols_.find(symbol) != symbols_.end()) {
        std::cout << "⚠️  Already subscribed to " << symbol << std::endl;
        return false;
    }
    
    try {
        auto symbol_data = std::make_unique<SymbolData>();
        symbol_data->orderbook = std::make_shared<OrderBook>();
        symbol_data->active = false;
        
        // Convert symbol format for Binance
        std::string binance_symbol = to_binance_symbol(symbol);
        
        // Create Binance connector
        symbol_data->connector = std::make_unique<BinanceConnector>(
            binance_symbol,
            [this, symbol, orderbook = symbol_data->orderbook](const OBUpdate& update) {
                orderbook->apply_update(update);
                http_server_.update_orderbook(symbol, *orderbook);
            }
        );
        
        // Start the connector
        symbol_data->connector->start();
        symbol_data->active = true;
        
        // Store the symbol data
        symbols_[symbol] = std::move(symbol_data);
        
        std::cout << "✅ Subscribed to " << symbol << " (Binance: " << binance_symbol << ")" << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ Failed to subscribe to " << symbol << ": " << e.what() << std::endl;
        return false;
    }
}

bool SymbolManager::unsubscribe_from_symbol(const std::string& symbol) {
    std::lock_guard<std::mutex> lock(symbols_mutex_);
    
    auto it = symbols_.find(symbol);
    if (it == symbols_.end()) {
        std::cout << "⚠️  Not subscribed to " << symbol << std::endl;
        return false;
    }
    
    // Stop the connector
    if (it->second->connector) {
        it->second->connector->stop();
    }
    
    // Remove from our map
    symbols_.erase(it);
    
    std::cout << "🛑 Unsubscribed from " << symbol << std::endl;
    return true;
}

std::vector<std::string> SymbolManager::get_active_symbols() const {
    std::lock_guard<std::mutex> lock(symbols_mutex_);
    
    std::vector<std::string> active_symbols;
    for (const auto& pair : symbols_) {
        if (pair.second->active) {
            active_symbols.push_back(pair.first);
        }
    }
    
    return active_symbols;
}

std::shared_ptr<OrderBook> SymbolManager::get_orderbook(const std::string& symbol) const {
    std::lock_guard<std::mutex> lock(symbols_mutex_);
    
    auto it = symbols_.find(symbol);
    if (it != symbols_.end()) {
        return it->second->orderbook;
    }
    
    return nullptr;
}

void SymbolManager::start_all() {
    std::lock_guard<std::mutex> lock(symbols_mutex_);
    
    for (auto& pair : symbols_) {
        if (pair.second->connector && !pair.second->active) {
            pair.second->connector->start();
            pair.second->active = true;
        }
    }
}

void SymbolManager::stop_all() {
    std::lock_guard<std::mutex> lock(symbols_mutex_);
    
    for (auto& pair : symbols_) {
        if (pair.second->connector && pair.second->active) {
            pair.second->connector->stop();
            pair.second->active = false;
        }
    }
}

std::string SymbolManager::to_binance_symbol(const std::string& api_symbol) {
    // Convert from API format (e.g., "BTCUSDT") to Binance format (e.g., "btcusdt")
    std::string binance_symbol = api_symbol;
    std::transform(binance_symbol.begin(), binance_symbol.end(), binance_symbol.begin(), ::tolower);
    return binance_symbol;
}

std::string SymbolManager::to_api_symbol(const std::string& binance_symbol) {
    // Convert from Binance format (e.g., "btcusdt") to API format (e.g., "BTCUSDT")
    std::string api_symbol = binance_symbol;
    std::transform(api_symbol.begin(), api_symbol.end(), api_symbol.begin(), ::toupper);
    return api_symbol;
}
