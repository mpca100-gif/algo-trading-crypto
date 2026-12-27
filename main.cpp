// algo-trading-crypto: Binance BTC/USDT market-maker PAPER trading engine.
// 24x7 simulation only - no exchange connection, no API keys, no real orders.
// Futures: 20 orders/sec, fee 0.02%. Spot: 10 orders/sec, fee 0.10%.
// Build: g++ -std=c++17 -O2 -o market_maker main.cpp && ./market_maker
#include <cmath>
#include <iomanip>
#include <iostream>
#include <queue>
#include <random>
#include <string>

struct Order { std::string side; double price; double qty; };

// Standard normal CDF, used by the Black-Scholes model.
double normCdf(double x) { return 0.5 * std::erfc(-x / std::sqrt(2.0)); }

// Black-Scholes call price -> used as a fair-value reference for quoting.
double blackScholesCall(double S, double K, double T, double r, double sigma) {
    double d1 = (std::log(S / K) + (r + 0.5 * sigma * sigma) * T) / (sigma * std::sqrt(T));
    double d2 = d1 - sigma * std::sqrt(T);
    return S * normCdf(d1) - K * std::exp(-r * T) * normCdf(d2);
}

struct MarketConfig { std::string name; int maxOrdersPerSec; double feeRate; };

class MarketMaker {
public:
    explicit MarketMaker(MarketConfig cfg) : cfg_(cfg) {}

    // Quote both sides around fair value; spread widens with volatility,
    // and inventory skew shifts quotes to keep the position balanced.
    void quote(double fairPrice, double volatility) {
        double halfSpread = fairPrice * (0.0005 + volatility);  // smart spread
        double skew = -inventory_ * fairPrice * 0.0001;
        double bid = fairPrice - halfSpread + skew;  // buy side
        double ask = fairPrice + halfSpread + skew;  // sell side
        enqueue({"BUY", bid, 0.01});
        enqueue({"SELL", ask, 0.01});
    }

    // FIFO queue mechanism with exchange-style rate limiting.
    void enqueue(const Order& o) {
        if ((int)queue_.size() >= cfg_.maxOrdersPerSec) return;  // rate limit
        queue_.push(o);
    }

    // Process queued orders against a simulated market price (paper fills).
    void processQueue(double marketPrice) {
        while (!queue_.empty()) {
            Order o = queue_.front(); queue_.pop();
            bool filled = (o.side == "BUY" && marketPrice <= o.price) ||
                          (o.side == "SELL" && marketPrice >= o.price);
            if (!filled) continue;
            double notional = o.price * o.qty;
            double fee = notional * cfg_.feeRate;  // fee calculation
            if (o.side == "BUY") { inventory_ += o.qty; cash_ -= notional + fee; }
            else { inventory_ -= o.qty; cash_ += notional - fee; }
            feesPaid_ += fee; ++fills_;
            std::cout << "  FILL " << o.side << " " << o.qty << " BTC @ "
                      << std::fixed << std::setprecision(2) << o.price
                      << "  fee=" << fee << " USDT\n";
        }
    }

    void report(double price) const {
        std::cout << cfg_.name << ": fills=" << fills_ << " inventory=" << inventory_
                  << " BTC cash=" << std::fixed << std::setprecision(2) << cash_
                  << " fees=" << feesPaid_ << " equity=" << cash_ + inventory_ * price << " USDT\n";
    }
private:
    MarketConfig cfg_;
    std::queue<Order> queue_;
    double inventory_ = 0.0, cash_ = 100000.0, feesPaid_ = 0.0;
    int fills_ = 0;
};

int main() {
    std::mt19937 rng(42);
    std::normal_distribution<double> shock(0.0, 0.001);
    double price = 95000.0;  // simulated BTC/USDT start price
    MarketMaker futures({"Futures (20/s, 0.02%)", 20, 0.0002});
    MarketMaker spot({"Spot    (10/s, 0.10%)", 10, 0.0010});
    std::cout << "BTC/USDT paper market maker (24x7 simulation)\n";
    for (int tick = 0; tick < 20; ++tick) {
        price *= (1.0 + shock(rng));  // simulated price walk
        double fair = price + blackScholesCall(price, price, 1.0/365, 0.05, 0.60) * 0.001;
        std::cout << "tick " << tick << " price=" << std::fixed << std::setprecision(2) << price << "\n";
        futures.quote(fair, 0.0008); futures.processQueue(price);
        spot.quote(fair, 0.0008);    spot.processQueue(price);
    }
    futures.report(price);
    spot.report(price);
    std::cout << "Paper trading only - not financial advice.\n";
    return 0;
}
