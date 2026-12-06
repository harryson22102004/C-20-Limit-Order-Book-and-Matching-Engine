# C++20 Limit Order Book and Matching Engine

An original educational single-threaded matching engine using integer-tick prices, price priority across levels, FIFO time priority within levels, partial fills, cancellation, and GTC/IOC/FOK time-in-force behavior.

## Design
- `std::map<Price, std::list<Order>>` stores price levels and FIFO resting queues.
- `std::unordered_map<OrderId, Location>` provides direct live-order lookup for cancellation.
- Integer ticks avoid floating-point price comparisons.
- Incoming orders execute at the resting maker price.
- FOK checks visible executable quantity before mutating the book.

## Build and test
```sh
make test
make sanitize
make bench
```

## Complexity notes
Insertion into a level is O(log L) to find the level plus O(1) queue append; cancel is average O(1) hash lookup plus O(1) list erase and O(log L) level cleanup when a level empties. Matching walks consumed levels and orders. Best ask and best bid are O(1) via map endpoints.

## Scope and limitations
This is a transparent reference implementation, not an exchange-ready matching engine. It is single-threaded, uses node-based standard containers, and does not implement self-trade prevention, stop orders, exchange protocol handling, persistence or risk controls. No lock-free or low-latency claim is made. Benchmark results must be reproduced on the target machine with a documented workload.
