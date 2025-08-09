#include "ui.h"
#include <iostream>
#include <iomanip>
#include <sstream>

// ANSI color codes
const std::string MarketUI::RED = "\033[31m";
const std::string MarketUI::GREEN = "\033[32m";
const std::string MarketUI::BLUE = "\033[34m";
const std::string MarketUI::YELLOW = "\033[33m";
const std::string MarketUI::CYAN = "\033[36m";
const std::string MarketUI::RESET = "\033[0m";
const std::string MarketUI::BOLD = "\033[1m";

// Constructor
MarketUI::MarketUI() : update_count_(0) {
    std::cout << BOLD << CYAN << "🚀 Binance Market Data Aggregator v1.0" << RESET << std::endl;
    std::cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" << std::endl;
}

// Destructor
MarketUI::~MarketUI() {
    std::cout << CYAN << "\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━" << RESET << std::endl;
}

void MarketUI::clear_screen() {
    std::cout << "\033[2J\033[1;1H";  // Clear screen and move cursor to top
}

void MarketUI::display_header(const std::string& symbol) {
	std::cout << BOLD << BLUE << "📈 " << symbol << " Order Book" << RESET;
	std::cout << YELLOW << " [Update #" << ++update_count_ << "]" << RESET << std::endl;
	std::cout << "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━" << std::endl;
}

std::string MarketUI::format_price(int64_t price_cents) {
	double price = price_cents / 100.0;
	std::stringstream ss;
	ss << std::fixed << std::setprecision(2) << "$" << price;
	return ss.str();
}

std::string MarketUI::format_size(int64_t size_micros) {
	double size = size_micros / 1000000.0;
	std::stringstream ss;
	if (size >= 1.0) {
		ss << std::fixed << std::setprecision(3) << size;
	} else {
		ss << std::fixed << std::setprecision(6) << size;
	}
	return ss.str();
}

void MarketUI::display_orderbook(const std::string& symbol, 
                          const std::vector<Level>& bids, 
                          const std::vector<Level>& asks) {
	
	// Clear screen for clean display
	clear_screen();
	
	// Display header
	display_header(symbol);
	
	// Calculate max lengths for formatting
	size_t max_levels = std::max(bids.size(), asks.size());
	if (max_levels == 0) {
		std::cout << RED << "⚠️  No market data available" << RESET << std::endl;
		return;
	}
	
	// Header row
	std::cout << std::left;
	std::cout << "│ " << GREEN << BOLD << std::setw(15) << "BID SIZE" << RESET;
	std::cout << "│ " << GREEN << BOLD << std::setw(12) << "BID PRICE" << RESET;
	std::cout << "│ " << RED << BOLD << std::setw(12) << "ASK PRICE" << RESET;
	std::cout << "│ " << RED << BOLD << std::setw(15) << "ASK SIZE" << RESET << "│" << std::endl;
	
	// Separator
	std::cout << "├─────────────────┼──────────────┼──────────────┼─────────────────┤" << std::endl;
	
	// Display order book levels
	size_t display_levels = std::min(max_levels, size_t(10));  // Show max 10 levels
	
	for (size_t i = 0; i < display_levels; ++i) {
		std::cout << "│ ";
		
		// Bid side
		if (i < bids.size()) {
			std::cout << GREEN << std::setw(15) << format_size(bids[i].size) << RESET;
			std::cout << "│ " << GREEN << std::setw(12) << format_price(bids[i].price) << RESET;
		} else {
			std::cout << std::setw(15) << "-";
			std::cout << "│ " << std::setw(12) << "-";
		}
		
		std::cout << "│ ";
		
		// Ask side
		if (i < asks.size()) {
			std::cout << RED << std::setw(12) << format_price(asks[i].price) << RESET;
			std::cout << "│ " << RED << std::setw(15) << format_size(asks[i].size) << RESET;
		} else {
			std::cout << std::setw(12) << "-";
			std::cout << "│ " << std::setw(15) << "-";
		}
		
		std::cout << "│" << std::endl;
	}
	
	// Bottom border
	std::cout << "└─────────────────┴──────────────┴──────────────┴─────────────────┘" << std::endl;
	
	// Display best bid/ask
	if (!bids.empty() && !asks.empty()) {
		double spread = (asks[0].price - bids[0].price) / 100.0;
		double mid_price = (bids[0].price + asks[0].price) / 200.0;
		
		std::cout << "\n" << BOLD << CYAN << "💰 Best Bid: " << RESET 
				  << GREEN << format_price(bids[0].price) << RESET
				  << CYAN << " | Best Ask: " << RESET 
				  << RED << format_price(asks[0].price) << RESET << std::endl;
		
		std::cout << BOLD << YELLOW << "📊 Spread: $" << std::fixed << std::setprecision(2) << spread
				  << " | Mid: $" << std::fixed << std::setprecision(2) << mid_price << RESET << std::endl;
	}
}

void MarketUI::display_stats(const std::string& symbol, double spread, double mid_price, 
					  int64_t total_bid_volume, int64_t total_ask_volume) {
	std::cout << "\n" << BOLD << BLUE << "📈 Market Statistics for " << symbol << RESET << std::endl;
	std::cout << "┌─────────────────────────────────────────────────┐" << std::endl;
	std::cout << "│ " << YELLOW << "Spread:       " << RESET << "$" << std::fixed << std::setprecision(2) << spread << std::endl;
	std::cout << "│ " << YELLOW << "Mid Price:    " << RESET << "$" << std::fixed << std::setprecision(2) << mid_price << std::endl;
	std::cout << "│ " << GREEN << "Bid Volume:   " << RESET << format_size(total_bid_volume) << " BTC" << std::endl;
	std::cout << "│ " << RED << "Ask Volume:   " << RESET << format_size(total_ask_volume) << " BTC" << std::endl;
	std::cout << "└─────────────────────────────────────────────────┘" << std::endl;
}
