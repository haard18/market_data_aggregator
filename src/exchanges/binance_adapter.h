#pragma once
#include <string>
#include <thread>
#include <atomic>
#include <functional>
#include <vector>
#include <ixwebsocket/IXWebSocket.h>
#include "orderbook.h"
#include <nlohmann/json.hpp>
class BinanceConnector {
public:
	using UpdateCallback = std::function<void(const OBUpdate&)>;

	BinanceConnector(const std::string& symbol, UpdateCallback cb);
	~BinanceConnector();

	void start();
	void stop();

private:
	void run();
	std::vector<OBUpdate> parse_update(const nlohmann::json& msg);

	std::string symbol_;
	std::string ws_url_;
	UpdateCallback callback_;
	std::atomic<bool> running_{false};
	std::thread worker_;
	ix::WebSocket ws_; // <---- Keep it here so it persists

};
