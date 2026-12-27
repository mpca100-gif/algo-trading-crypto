# algo-trading-crypto

Crypto market-maker **paper trading** engine for Binance BTC/USDT, running 24x7, written in C++17.

## Features
- Market making on BTC/USDT (Binance), 24x7 — crypto markets never close
- Futures mode: up to 20 orders/sec, modelled fee 0.02% per trade
- Spot mode: up to 10 orders/sec, modelled fee 0.10% per trade
- FIFO order queue mechanism for simulated order placement and fills
- Black-Scholes pricing model for fair-value estimation and volatility-aware quoting
- Two-sided quoting: buy (bid) and sell (ask) orders placed around the model price
- Fee calculation on every simulated fill so net P&L is realistic
- No API keys or credentials anywhere in the code

## Strategy
The engine estimates a fair price with a Black-Scholes style model, then quotes both sides of the book:

- **Bid** = fair price − half-spread (buy side)
- **Ask** = fair price + half-spread (sell side)

Profit comes from capturing the spread between buys and sells, minus trading fees. The spread widens when volatility rises, and inventory skew shifts quotes to keep the position balanced. Orders pass through a rate-limited FIFO queue (20/sec futures, 10/sec spot) so the simulation respects exchange-style order limits.

## Build & run
```bash
g++ -std=c++17 -O2 -o market_maker main.cpp
./market_maker
```

## Disclaimer
This is a **paper-trading / educational simulation only**. It does not connect to any exchange, does not place real orders, and uses simulated prices. Nothing here is financial advice. Cryptocurrency trading is highly risky; never trade money you cannot afford to lose.
