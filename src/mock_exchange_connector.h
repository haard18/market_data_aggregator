#pragma once
#include "exchange_connector.h"
#include <random>
#include <thread>
#include <chrono>

class MockExchangeConnector : public ExchangeConnector {
public:
    MockExchangeConnector(const std::string& name) : name_(name) {}

    void connect() override {
        // Simulate network connection delay
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    void subscribe(const std::string& symbol) override {
        symbol_ = symbol;
        running_ = true;
        worker_ = std::thread([this]() { this->generate_data(); });
    }

    void set_update_callback(UpdateCallback cb) override {
        callback_ = cb;
    }

    ~MockExchangeConnector() {
        running_ = false;
        if (worker_.joinable()) worker_.join();
    }

private:
    void generate_data() {
        std::mt19937 rng(std::random_device{}());
        std::uniform_int_distribution<int64_t> price_dist(10000, 60000);
        std::uniform_int_distribution<int64_t> size_dist(1, 10);

        while (running_) {
            OBUpdate update;
            update.price = price_dist(rng);
            update.size  = size_dist(rng);
            update.side  = (rng() % 2 == 0) ? Side::Bid : Side::Ask;
            update.exchange = name_;

            if (callback_) {
                callback_(update);
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
    }

    std::string name_;
    std::string symbol_;
    UpdateCallback callback_;
    bool running_ = false;
    std::thread worker_;
};
