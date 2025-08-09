#include "http_server.h"
#include <nlohmann/json.hpp>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <cctype>

HttpServer::HttpServer(int port) : running_(false), port_(port) {
    setup_routes();
}

HttpServer::~HttpServer() {
    stop();
}

void HttpServer::start() {
    if (running_.load()) {
        return;
    }
    
    running_ = true;
    server_thread_ = std::thread([this]() {
        std::cout << "🌐 HTTP Server starting on port " << port_ << std::endl;
        std::cout << "📊 API Endpoints:" << std::endl;
        std::cout << "   GET /api/orderbook/{symbol} - Get orderbook data" << std::endl;
        std::cout << "   POST /api/subscribe/{symbol} - Subscribe to symbol" << std::endl;
        std::cout << "   DELETE /api/unsubscribe/{symbol} - Unsubscribe from symbol" << std::endl;
        std::cout << "   GET /api/symbols - List available symbols" << std::endl;
        std::cout << "   GET /api/health - Health check" << std::endl;
        std::cout << "   GET / - Serve static files" << std::endl << std::endl;
        
        server_.listen("0.0.0.0", port_);
    });
}

void HttpServer::stop() {
    if (!running_.load()) {
        return;
    }
    
    running_ = false;
    server_.stop();
    
    if (server_thread_.joinable()) {
        server_thread_.join();
    }
    
    std::cout << "🛑 HTTP Server stopped" << std::endl;
}

void HttpServer::set_subscription_callbacks(SymbolSubscriptionCallback on_subscribe, 
                                           SymbolUnsubscriptionCallback on_unsubscribe) {
    on_subscribe_ = on_subscribe;
    on_unsubscribe_ = on_unsubscribe;
}

std::vector<std::string> HttpServer::get_active_symbols() const {
    std::lock_guard<std::mutex> lock(data_mutex_);
    std::vector<std::string> symbols;
    for (const auto& pair : orderbooks_) {
        symbols.push_back(pair.first);
    }
    return symbols;
}

void HttpServer::update_orderbook(const std::string& symbol, const OrderBook& orderbook) {
    std::lock_guard<std::mutex> lock(data_mutex_);
    orderbooks_[symbol] = std::make_shared<OrderBook>(orderbook);
}

void HttpServer::setup_routes() {
    // Enable CORS for all routes
    server_.set_pre_routing_handler([](const httplib::Request& req, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
        return httplib::Server::HandlerResponse::Unhandled;
    });

    // Handle OPTIONS requests for CORS
    server_.Options(".*", [](const httplib::Request&, httplib::Response& res) {
        return;
    });

    // Health check endpoint
    server_.Get("/api/health", [](const httplib::Request&, httplib::Response& res) {
        nlohmann::json response = {
            {"status", "healthy"},
            {"timestamp", std::time(nullptr)},
            {"service", "Market Data Aggregator"}
        };
        res.set_content(response.dump(), "application/json");
    });

    // Get orderbook for specific symbol
    server_.Get("/api/orderbook/([^/]+)", [this](const httplib::Request& req, httplib::Response& res) {
        std::string symbol = req.matches[1];
        
        std::lock_guard<std::mutex> lock(data_mutex_);
        auto it = orderbooks_.find(symbol);
        
        if (it == orderbooks_.end()) {
            nlohmann::json error = {
                {"error", "Symbol not found"},
                {"symbol", symbol},
                {"available_symbols", nlohmann::json::array()}
            };
            
            for (const auto& pair : orderbooks_) {
                error["available_symbols"].push_back(pair.first);
            }
            
            res.status = 404;
            res.set_content(error.dump(), "application/json");
            return;
        }
        
        std::string json_data = orderbook_to_json(symbol, *it->second);
        res.set_content(json_data, "application/json");
    });

    // List all available symbols
    server_.Get("/api/symbols", [this](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(data_mutex_);
        
        nlohmann::json symbols = nlohmann::json::array();
        for (const auto& pair : orderbooks_) {
            symbols.push_back(pair.first);
        }
        
        nlohmann::json response = {
            {"symbols", symbols},
            {"count", symbols.size()}
        };
        
        res.set_content(response.dump(), "application/json");
    });

    // Subscribe to a new symbol
    server_.Post("/api/subscribe/([^/]+)", [this](const httplib::Request& req, httplib::Response& res) {
        std::string symbol = req.matches[1];
        std::transform(symbol.begin(), symbol.end(), symbol.begin(), ::toupper);
        
        // Check if already subscribed
        {
            std::lock_guard<std::mutex> lock(data_mutex_);
            if (orderbooks_.find(symbol) != orderbooks_.end()) {
                nlohmann::json response = {
                    {"success", true},
                    {"message", "Already subscribed to " + symbol},
                    {"symbol", symbol}
                };
                res.set_content(response.dump(), "application/json");
                return;
            }
        }
        
        // Call subscription callback if available
        if (on_subscribe_) {
            on_subscribe_(symbol);
            nlohmann::json response = {
                {"success", true},
                {"message", "Subscription requested for " + symbol},
                {"symbol", symbol}
            };
            res.set_content(response.dump(), "application/json");
        } else {
            nlohmann::json response = {
                {"success", false},
                {"message", "Subscription service not available"},
                {"symbol", symbol}
            };
            res.status = 503;
            res.set_content(response.dump(), "application/json");
        }
    });

    // Unsubscribe from a symbol
    server_.Delete("/api/unsubscribe/([^/]+)", [this](const httplib::Request& req, httplib::Response& res) {
        std::string symbol = req.matches[1];
        std::transform(symbol.begin(), symbol.end(), symbol.begin(), ::toupper);
        
        // Check if subscribed
        {
            std::lock_guard<std::mutex> lock(data_mutex_);
            auto it = orderbooks_.find(symbol);
            if (it == orderbooks_.end()) {
                nlohmann::json response = {
                    {"success", false},
                    {"message", "Not subscribed to " + symbol},
                    {"symbol", symbol}
                };
                res.status = 404;
                res.set_content(response.dump(), "application/json");
                return;
            }
            
            // Remove from our storage
            orderbooks_.erase(it);
        }
        
        // Call unsubscription callback if available
        if (on_unsubscribe_) {
            on_unsubscribe_(symbol);
        }
        
        nlohmann::json response = {
            {"success", true},
            {"message", "Unsubscribed from " + symbol},
            {"symbol", symbol}
        };
        res.set_content(response.dump(), "application/json");
    });

    // Serve simple HTML page for testing
    server_.Get("/", [](const httplib::Request&, httplib::Response& res) {
        std::string html = R"(
<!DOCTYPE html>
<html>
<head>
    <title>Market Data Aggregator</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 40px; background: #f5f5f5; }
        .container { max-width: 800px; margin: 0 auto; background: white; padding: 30px; border-radius: 10px; box-shadow: 0 2px 10px rgba(0,0,0,0.1); }
        h1 { color: #333; text-align: center; }
        .endpoint { background: #f8f9fa; padding: 15px; margin: 10px 0; border-radius: 5px; border-left: 4px solid #007bff; }
        .method { font-weight: bold; color: #007bff; }
        pre { background: #e9ecef; padding: 10px; border-radius: 3px; overflow-x: auto; }
        .status { text-align: center; padding: 20px; background: #d4edda; border-radius: 5px; margin: 20px 0; }
    </style>
</head>
<body>
    <div class="container">
        <h1>📊 Market Data Aggregator API</h1>
        
        <div class="status">
            <h3>🟢 Server Running</h3>
            <p>Real-time cryptocurrency market data from Binance</p>
        </div>
        
        <h2>Available Endpoints:</h2>
        
        <div class="endpoint">
            <div class="method">GET /api/health</div>
            <p>Health check endpoint</p>
        </div>
        
        <div class="endpoint">
            <div class="method">GET /api/symbols</div>
            <p>List all available trading symbols</p>
        </div>
        
        <div class="endpoint">
            <div class="method">GET /api/orderbook/{symbol}</div>
            <p>Get real-time orderbook data for a specific symbol (e.g., /api/orderbook/BTCUSDT)</p>
        </div>
        
        <div class="endpoint">
            <div class="method">POST /api/subscribe/{symbol}</div>
            <p>Subscribe to a new trading pair (e.g., POST /api/subscribe/ETHUSDT)</p>
        </div>
        
        <div class="endpoint">
            <div class="method">DELETE /api/unsubscribe/{symbol}</div>
            <p>Unsubscribe from a trading pair</p>
        </div>
        
        <h2>Example Usage:</h2>
        <pre>
// Subscribe to a new symbol
fetch('/api/subscribe/ETHUSDT', { method: 'POST' })
  .then(response => response.json())
  .then(data => console.log('Subscription:', data));

// Fetch orderbook data
fetch('/api/orderbook/BTCUSDT')
  .then(response => response.json())
  .then(data => {
    console.log('Bids:', data.bids);
    console.log('Asks:', data.asks);
    console.log('Spread:', data.spread);
  });

// List all active symbols
fetch('/api/symbols')
  .then(response => response.json())
  .then(data => console.log('Active symbols:', data.symbols));
        </pre>
        
        <p style="text-align: center; margin-top: 30px; color: #666;">
            Build your React UI using these endpoints!
        </p>
    </div>
</body>
</html>
)";
        res.set_content(html, "text/html");
    });
}

std::string HttpServer::orderbook_to_json(const std::string& symbol, const OrderBook& orderbook) {
    nlohmann::json response;
    
    response["symbol"] = symbol;
    response["timestamp"] = std::time(nullptr);
    
    // Get top 20 levels for each side
    auto bids = orderbook.top_bids(20);
    auto asks = orderbook.top_asks(20);
    
    // Convert bids
    response["bids"] = nlohmann::json::array();
    for (const auto& bid : bids) {
        response["bids"].push_back({
            {"price", format_price(bid.price)},
            {"size", format_size(bid.size)},
            {"price_raw", bid.price},
            {"size_raw", bid.size}
        });
    }
    
    // Convert asks
    response["asks"] = nlohmann::json::array();
    for (const auto& ask : asks) {
        response["asks"].push_back({
            {"price", format_price(ask.price)},
            {"size", format_size(ask.size)},
            {"price_raw", ask.price},
            {"size_raw", ask.size}
        });
    }
    
    // Calculate spread and mid price
    if (!bids.empty() && !asks.empty()) {
        double best_bid = bids[0].price / 100.0;
        double best_ask = asks[0].price / 100.0;
        
        response["best_bid"] = format_price(bids[0].price);
        response["best_ask"] = format_price(asks[0].price);
        response["spread"] = best_ask - best_bid;
        response["mid_price"] = (best_bid + best_ask) / 2.0;
        
        // Calculate total volumes
        int64_t total_bid_volume = 0;
        int64_t total_ask_volume = 0;
        
        for (const auto& bid : bids) {
            total_bid_volume += bid.size;
        }
        for (const auto& ask : asks) {
            total_ask_volume += ask.size;
        }
        
        response["total_bid_volume"] = format_size(total_bid_volume);
        response["total_ask_volume"] = format_size(total_ask_volume);
    }
    
    return response.dump(2);  // Pretty print with 2 space indentation
}

std::string HttpServer::format_price(int64_t price_cents) {
    double price = price_cents / 100.0;
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(2) << price;
    return ss.str();
}

std::string HttpServer::format_size(int64_t size_micros) {
    double size = size_micros / 1000000.0;
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(6) << size;
    return ss.str();
}
