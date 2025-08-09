#include "binance_adapter.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <ixwebsocket/IXWebSocket.h>
#include <nlohmann/json.hpp>
#include <vector>
#include <stdexcept>
#include <sstream>
#include <iomanip>

BinanceConnector::BinanceConnector(const std::string& symbol, UpdateCallback cb)
    : symbol_(symbol), callback_(cb) 
{
    ws_url_ = "wss://stream.binance.com:9443/ws/" + symbol_ + "@depth5@100ms";
}

BinanceConnector::~BinanceConnector() {
    stop();
}

void BinanceConnector::start() {
    running_ = true;
    worker_ = std::thread(&BinanceConnector::run, this);
}

void BinanceConnector::stop() {
    running_ = false;
    if (worker_.joinable()) worker_.join();
}

void BinanceConnector::run() {
    ws_.setUrl(ws_url_);

    ws_.setOnMessageCallback([this](const ix::WebSocketMessagePtr& msg) {
        if (msg->type == ix::WebSocketMessageType::Message) {
            try {
                auto json_msg = nlohmann::json::parse(msg->str);
                auto updates = parse_update(json_msg);
                for (auto& u : updates) {
                    callback_(u);
                }
            } catch (const std::exception& e) {
                std::cerr << "[BinanceConnector] JSON parse error: " << e.what() << std::endl;
            }
        }
    });

    ws_.start();

    while (running_) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    ws_.stop();
}

std::vector<OBUpdate> BinanceConnector::parse_update(const nlohmann::json& msg) {
    std::vector<OBUpdate> updates;

    auto parse_side = [&](const nlohmann::json& arr, Side side) {
        for (const auto& level : arr) {
            if (level.size() < 2) continue;

            // Binance sends prices and sizes as strings, so we need to parse them
            double price = std::stod(level[0].get<std::string>());
            double size  = std::stod(level[1].get<std::string>());

            OBUpdate u;
            u.price = static_cast<int64_t>(price * 100);  // Convert to cents/basis points
            u.size = static_cast<int64_t>(size * 1000000); // Convert to micro units
            u.side = side;
            u.exchange = "Binance";

            // Debug log before pushing
            // std::cout << "[Binance Parsed] "
            //           << (side == Side::Bid ? "Bid" : "Ask")
            //           << " | Price: " << price
            //           << " | Size: " << size << '\n';

            updates.push_back(u);
        }
    };

    try {
        if (msg.contains("bids") && msg["bids"].is_array()) {
            parse_side(msg["bids"], Side::Bid);
        }
        if (msg.contains("asks") && msg["asks"].is_array()) {
            parse_side(msg["asks"], Side::Ask);
        }
    } catch (const std::exception& e) {
        std::cerr << "[BinanceConnector] parse_update error: " << e.what() << std::endl;
    }

    return updates;
}
