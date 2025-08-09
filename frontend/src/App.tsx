import React, { useEffect, useState } from "react";

type Order = {
  price: string;
  size: string;
};

type OrderBook = {
  bids: Order[];
  asks: Order[];
  best_bid: string;
  best_ask: string;
  mid_price: number;
  spread: number;
};

export default function OrderBookUI() {
  const [symbol, setSymbol] = useState("BTCUSDT");
  const [inputSymbol, setInputSymbol] = useState("BTCUSDT");
  const [orderBook, setOrderBook] = useState<OrderBook | null>(null);
  const [subscribedSymbols, setSubscribedSymbols] = useState<string[]>([]);
  const [error, setError] = useState<string | null>(null);
  const [isLoading, setIsLoading] = useState(false);

  // Fetch subscribed symbols list
  const fetchSymbols = async () => {
    try {
      const res = await fetch("http://localhost:8080/api/symbols");
      const data = await res.json();
      setSubscribedSymbols(Array.isArray(data.symbols) ? data.symbols : []);
    } catch (e) {
      console.error("Failed to fetch symbols", e);
      setSubscribedSymbols([]);
    }
  };

  // Fetch order book for selected symbol
  const fetchOrderBook = async (sym: string) => {
    try {
      const res = await fetch(`http://localhost:8080/api/orderbook/${sym}`);
      if (!res.ok) throw new Error("Order book not found");
      const data = await res.json();
      setOrderBook(data);
      setError(null);
    } catch (e) {
      console.error(e);
      setOrderBook(null);
      setError(`Failed to load order book for ${sym}`);
    }
  };

  // On symbol change, fetch its order book
  useEffect(() => {
    fetchOrderBook(symbol);
    const interval = setInterval(() => fetchOrderBook(symbol), 1000);
    return () => clearInterval(interval);
  }, [symbol]);

  // Refresh symbols list on mount
  useEffect(() => {
    fetchSymbols();
  }, []);

  // Subscribe to a new symbol
  const subscribeSymbol = async () => {
    const sym = inputSymbol.toUpperCase();
    setIsLoading(true);
    try {
      const res = await fetch(`http://localhost:8080/api/subscribe/${sym}`, {
        method: "POST",
      });
      if (!res.ok) throw new Error("Subscribe failed");
      await fetchSymbols();
      setSymbol(sym);
      setError(null);
    } catch (e) {
      console.error(e);
      setError(`Failed to subscribe to ${sym}`);
    } finally {
      setIsLoading(false);
    }
  };

  // Unsubscribe from the current symbol
  const unsubscribeSymbol = async () => {
    setIsLoading(true);
    try {
      const res = await fetch(
        `http://localhost:8080/api/unsubscribe/${symbol}`,
        { method: "DELETE" }
      );
      if (!res.ok) throw new Error("Unsubscribe failed");
      await fetchSymbols();
      // Switch to BTCUSDT or first available symbol after unsubscribing
      const fallback = subscribedSymbols.includes("BTCUSDT")
        ? "BTCUSDT"
        : subscribedSymbols[0] || "";
      setSymbol(fallback);
      setError(null);
    } catch (e) {
      console.error(e);
      setError(`Failed to unsubscribe from ${symbol}`);
    } finally {
      setIsLoading(false);
    }
  };

  const handleKeyPress = (e: React.KeyboardEvent) => {
    if (e.key === 'Enter' && !isLoading) {
      subscribeSymbol();
    }
  };

  return (
    <div className="min-h-screen bg-gradient-to-br from-slate-900 via-slate-800 to-slate-900 py-8 px-4">
      <div className="max-w-5xl mx-auto">
        {/* Header */}
        <div className="text-center mb-8">
          <h1 className="text-4xl font-bold bg-gradient-to-r from-blue-400 to-purple-500 bg-clip-text text-transparent mb-2">
            Order Book Viewer
          </h1>
          <p className="text-slate-400 text-lg">Real-time market depth visualization</p>
        </div>

        {/* Controls Card */}
        <div className="bg-slate-800/50 backdrop-blur-sm border border-slate-700/50 rounded-xl p-6 mb-6 shadow-2xl">
          <div className="flex flex-col sm:flex-row gap-4 items-center justify-center mb-6">
            <div className="flex gap-3">
              <input
                type="text"
                value={inputSymbol}
                onChange={(e) => setInputSymbol(e.target.value.toUpperCase())}
                onKeyPress={handleKeyPress}
                className="px-4 py-2.5 bg-slate-700 border border-slate-600 rounded-lg text-white placeholder-slate-400 focus:outline-none focus:ring-2 focus:ring-blue-500 focus:border-transparent transition-all duration-200 w-48"
                placeholder="Symbol e.g. ETHUSDT"
                disabled={isLoading}
              />
              <button
                onClick={subscribeSymbol}
                disabled={isLoading}
                className="px-6 py-2.5 bg-gradient-to-r from-emerald-500 to-green-600 text-white font-semibold rounded-lg hover:from-emerald-600 hover:to-green-700 focus:outline-none focus:ring-2 focus:ring-green-500 focus:ring-offset-2 focus:ring-offset-slate-800 transition-all duration-200 disabled:opacity-50 disabled:cursor-not-allowed"
              >
                {isLoading ? "..." : "Subscribe"}
              </button>
              <button
                onClick={unsubscribeSymbol}
                disabled={symbol === "BTCUSDT" || isLoading}
                title={symbol === "BTCUSDT" ? "Cannot unsubscribe from BTCUSDT" : ""}
                className="px-6 py-2.5 bg-gradient-to-r from-red-500 to-red-600 text-white font-semibold rounded-lg hover:from-red-600 hover:to-red-700 focus:outline-none focus:ring-2 focus:ring-red-500 focus:ring-offset-2 focus:ring-offset-slate-800 transition-all duration-200 disabled:opacity-50 disabled:cursor-not-allowed"
              >
                Unsubscribe
              </button>
            </div>
          </div>

          {/* Subscribed Symbols */}
          <div className="text-center">
            <div className="text-slate-300 font-medium mb-3">Subscribed Symbols</div>
            <div className="flex flex-wrap justify-center gap-2">
              {subscribedSymbols.length === 0 ? (
                <span className="text-slate-500 italic">None</span>
              ) : (
                subscribedSymbols.map((sym) => (
                  <button
                    key={sym}
                    onClick={() => setSymbol(sym)}
                    className={`px-4 py-2 rounded-lg font-medium transition-all duration-200 ${
                      sym === symbol
                        ? 'bg-blue-600 text-white border-2 border-blue-400 shadow-lg shadow-blue-500/25'
                        : 'bg-slate-700 text-slate-300 border border-slate-600 hover:bg-slate-600 hover:text-white'
                    }`}
                  >
                    {sym}
                  </button>
                ))
              )}
            </div>
          </div>
        </div>

        {/* Error Message */}
        {error && (
          <div className="bg-red-900/20 border border-red-500/30 text-red-400 px-4 py-3 rounded-lg mb-6 text-center backdrop-blur-sm">
            <div className="flex items-center justify-center gap-2">
              <span className="text-red-500">⚠</span>
              {error}
            </div>
          </div>
        )}

        {/* Order Book */}
        {!orderBook ? (
          <div className="text-center py-16">
            <div className="inline-flex items-center gap-3 text-slate-400">
              <div className="animate-spin w-6 h-6 border-2 border-blue-500 border-t-transparent rounded-full"></div>
              <span className="text-lg">Loading order book for {symbol}...</span>
            </div>
          </div>
        ) : (
          <div className="bg-slate-800/50 backdrop-blur-sm border border-slate-700/50 rounded-xl p-6 shadow-2xl">
            {/* Order Book Header */}
            <div className="text-center mb-6">
              <h2 className="text-2xl font-bold text-white mb-4">{symbol} Order Book</h2>
              <div className="grid grid-cols-2 md:grid-cols-4 gap-4 text-sm">
                <div className="bg-slate-700/50 rounded-lg p-3">
                  <div className="text-slate-400 mb-1">Best Bid</div>
                  <div className="text-green-400 font-bold text-lg">${orderBook.best_bid}</div>
                </div>
                <div className="bg-slate-700/50 rounded-lg p-3">
                  <div className="text-slate-400 mb-1">Best Ask</div>
                  <div className="text-red-400 font-bold text-lg">${orderBook.best_ask}</div>
                </div>
                <div className="bg-slate-700/50 rounded-lg p-3">
                  <div className="text-slate-400 mb-1">Spread</div>
                  <div className="text-yellow-400 font-bold text-lg">${orderBook.spread.toFixed(2)}</div>
                </div>
                <div className="bg-slate-700/50 rounded-lg p-3">
                  <div className="text-slate-400 mb-1">Mid Price</div>
                  <div className="text-blue-400 font-bold text-lg">${orderBook.mid_price.toFixed(2)}</div>
                </div>
              </div>
            </div>

            {/* Order Book Tables */}
            <div className="grid md:grid-cols-2 gap-6">
              {/* Bids Table */}
              <div className="bg-slate-900/50 rounded-lg overflow-hidden border border-slate-600/30">
                <div className="bg-gradient-to-r from-green-600 to-green-700 px-4 py-3">
                  <h3 className="text-white font-semibold flex items-center gap-2">
                    📈 Bids (Buy Orders)
                  </h3>
                </div>
                <div className="overflow-x-auto">
                  <table className="w-full">
                    <thead className="bg-slate-800">
                      <tr>
                        <th className="px-4 py-3 text-right text-slate-300 font-medium">Size</th>
                        <th className="px-4 py-3 text-right text-slate-300 font-medium">Price</th>
                      </tr>
                    </thead>
                    <tbody>
                      {orderBook.bids.map(({ price, size }, i) => (
                        <tr
                          key={i}
                          className={`border-b border-slate-700/30 hover:bg-slate-700/20 transition-colors duration-150 ${
                            price === orderBook.best_bid
                              ? 'bg-green-600/20 border-green-500/30'
                              : ''
                          }`}
                        >
                          <td className={`px-4 py-2 text-right font-mono ${
                            price === orderBook.best_bid ? 'text-green-300 font-semibold' : 'text-slate-300'
                          }`}>
                            {size}
                          </td>
                          <td className={`px-4 py-2 text-right font-mono ${
                            price === orderBook.best_bid ? 'text-green-300 font-semibold' : 'text-slate-300'
                          }`}>
                            ${price}
                          </td>
                        </tr>
                      ))}
                    </tbody>
                  </table>
                </div>
              </div>

              {/* Asks Table */}
              <div className="bg-slate-900/50 rounded-lg overflow-hidden border border-slate-600/30">
                <div className="bg-gradient-to-r from-red-600 to-red-700 px-4 py-3">
                  <h3 className="text-white font-semibold flex items-center gap-2">
                    📉 Asks (Sell Orders)
                  </h3>
                </div>
                <div className="overflow-x-auto">
                  <table className="w-full">
                    <thead className="bg-slate-800">
                      <tr>
                        <th className="px-4 py-3 text-right text-slate-300 font-medium">Price</th>
                        <th className="px-4 py-3 text-right text-slate-300 font-medium">Size</th>
                      </tr>
                    </thead>
                    <tbody>
                      {orderBook.asks.map(({ price, size }, i) => (
                        <tr
                          key={i}
                          className={`border-b border-slate-700/30 hover:bg-slate-700/20 transition-colors duration-150 ${
                            price === orderBook.best_ask
                              ? 'bg-red-600/20 border-red-500/30'
                              : ''
                          }`}
                        >
                          <td className={`px-4 py-2 text-right font-mono ${
                            price === orderBook.best_ask ? 'text-red-300 font-semibold' : 'text-slate-300'
                          }`}>
                            ${price}
                          </td>
                          <td className={`px-4 py-2 text-right font-mono ${
                            price === orderBook.best_ask ? 'text-red-300 font-semibold' : 'text-slate-300'
                          }`}>
                            {size}
                          </td>
                        </tr>
                      ))}
                    </tbody>
                  </table>
                </div>
              </div>
            </div>

            {/* Footer */}
            <div className="text-center mt-6 text-slate-500 text-sm">
              Updates every second • Best prices highlighted
            </div>
          </div>
        )}
      </div>
    </div>
  );
}