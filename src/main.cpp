#include "exchanges/binance_adapter.h"
#include "consolidated_orderbook.h"
#include "ui.h"
#include "http_server.h"
#include "symbol_manager.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <iomanip>

int main() {
	std::cout << "=== Dynamic Market Data Aggregator with HTTP API ===\n";
	std::cout << "🚀 Starting with support for multiple trading pairs...\n\n";

	// Create HTTP server
	HttpServer http_server(8080);
	
	// Create symbol manager
	SymbolManager symbol_manager(http_server);
	
	// Start HTTP server
	http_server.start();

	// Subscribe to initial symbol (BTC/USDT)
	std::cout << "📊 Subscribing to initial trading pair: BTCUSDT\n";
	symbol_manager.subscribe_to_symbol("BTCUSDT");

	// Create UI instance
	MarketUI ui;

	std::cout << "\n🚀 Services started:" << std::endl;
	std::cout << "   📊 Market Data: Dynamic subscription support" << std::endl;
	std::cout << "   🌐 HTTP API: http://localhost:8080" << std::endl;
	std::cout << "   💻 Terminal UI: Active" << std::endl;
	std::cout << "\n🔧 API Usage:" << std::endl;
	std::cout << "   Subscribe:   POST http://localhost:8080/api/subscribe/ETHUSDT" << std::endl;
	std::cout << "   Unsubscribe: DELETE http://localhost:8080/api/unsubscribe/ETHUSDT" << std::endl;
	std::cout << "   Get Data:    GET http://localhost:8080/api/orderbook/BTCUSDT" << std::endl;
	std::cout << "   List All:    GET http://localhost:8080/api/symbols" << std::endl << std::endl;

	// Enhanced display loop with UI
	for (int i = 0; i < 1000; ++i) {  // Run for a long time
		std::this_thread::sleep_for(std::chrono::seconds(3));  // Update every 3 seconds
		
		// Get active symbols
		auto active_symbols = symbol_manager.get_active_symbols();
		
		if (!active_symbols.empty()) {
			// Display the first active symbol's orderbook
			std::string display_symbol = active_symbols[0];
			auto orderbook = symbol_manager.get_orderbook(display_symbol);
			
			if (orderbook) {
				auto bids = orderbook->top_bids(8);  // Top 8 levels
				auto asks = orderbook->top_asks(8);  // Top 8 levels
				
				// Display using UI
				ui.display_orderbook(display_symbol, bids, asks);
			}
		}
		
		// Show statistics every 15 seconds
		if (i % 5 == 0) {  // Every 15 seconds
			std::cout << "\n📊 System Status:" << std::endl;
			std::cout << "   Active Symbols: " << active_symbols.size() << " [";
			for (size_t j = 0; j < active_symbols.size(); ++j) {
				std::cout << active_symbols[j];
				if (j < active_symbols.size() - 1) std::cout << ", ";
			}
			std::cout << "]" << std::endl;
			std::cout << "   🌐 API: http://localhost:8080" << std::endl;
			std::cout << "   ⏱️  Uptime: " << (i * 3) << " seconds" << std::endl;
		}
	}

	symbol_manager.stop_all();
	http_server.stop();
	std::cout << "\n=== Dynamic Market Data Aggregator Stopped ===\n";
	return 0;
}
