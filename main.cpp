#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <list>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

using OrderId = std::uint64_t;
using Price = std::int64_t;
using Quantity = std::uint64_t;
enum class Side { Buy, Sell };
enum class Tif { GTC, IOC, FOK };
struct Order { OrderId id; Side side; Price price; Quantity qty; };
struct Trade { OrderId maker, taker; Price price; Quantity qty; };
struct AddResult { bool accepted{}; Quantity filled{}; Quantity resting{}; std::vector<Trade> trades; std::string reason; };

class OrderBook {
  using Queue = std::list<Order>;
  using Levels = std::map<Price, Queue>;
  struct Location { Side side; Price price; Queue::iterator it; };
  Levels bids_;
  Levels asks_;
  std::unordered_map<OrderId, Location> index_;

  bool crosses(Side incoming, Price px) const {
    if (incoming == Side::Buy) return !asks_.empty() && px >= asks_.begin()->first;
    return !bids_.empty() && px <= bids_.rbegin()->first;
  }
  std::optional<Price> best_opposite(Side incoming) const {
    if (incoming == Side::Buy) {
      if (asks_.empty()) return {};
      return asks_.begin()->first;
    }
    if (bids_.empty()) return {};
    return bids_.rbegin()->first;
  }
  Quantity executable(Side side, Price limit) const {
    Quantity sum=0;
    if (side == Side::Buy) {
      for (const auto& [p,q] : asks_) { if (p>limit) break; for (const auto& o:q) sum+=o.qty; }
    } else {
      for (auto it=bids_.rbegin(); it!=bids_.rend(); ++it) { if (it->first<limit) break; for (const auto& o:it->second) sum+=o.qty; }
    }
    return sum;
  }
  void rest(Order order) {
    auto& levels = order.side==Side::Buy ? bids_ : asks_;
    auto& q = levels[order.price]; q.push_back(order);
    auto it=std::prev(q.end()); index_.emplace(order.id, Location{order.side,order.price,it});
  }
public:
  AddResult add(Order order, Tif tif=Tif::GTC) {
    AddResult r;
    if (!order.id || !order.qty) { r.reason="order id and quantity must be non-zero"; return r; }
    if (index_.contains(order.id)) { r.reason="duplicate live order id"; return r; }
    if (tif==Tif::FOK && executable(order.side,order.price)<order.qty) { r.reason="FOK not fully executable"; return r; }
    r.accepted=true; Quantity remaining=order.qty;
    while (remaining && crosses(order.side,order.price)) {
      auto price=*best_opposite(order.side);
      auto& levels = order.side==Side::Buy ? asks_ : bids_;
      auto level=levels.find(price); auto& q=level->second;
      while (remaining && !q.empty()) {
        auto& maker=q.front(); Quantity traded=std::min(remaining,maker.qty);
        r.trades.push_back({maker.id,order.id,price,traded});
        maker.qty-=traded; remaining-=traded; r.filled+=traded;
        if (!maker.qty) { index_.erase(maker.id); q.pop_front(); }
      }
      if (q.empty()) levels.erase(level);
    }
    if (remaining && tif==Tif::GTC) { order.qty=remaining; rest(order); r.resting=remaining; }
    return r;
  }
  bool cancel(OrderId id) {
    auto found=index_.find(id); if (found==index_.end()) return false;
    auto loc=found->second; auto& levels=loc.side==Side::Buy ? bids_ : asks_;
    auto level=levels.find(loc.price); level->second.erase(loc.it);
    if (level->second.empty()) levels.erase(level);
    index_.erase(found); return true;
  }
  std::optional<Price> best_bid() const { if(bids_.empty()) return {}; return bids_.rbegin()->first; }
  std::optional<Price> best_ask() const { if(asks_.empty()) return {}; return asks_.begin()->first; }
  bool uncrossed() const { return bids_.empty() || asks_.empty() || bids_.rbegin()->first < asks_.begin()->first; }
  std::size_t live_orders() const { return index_.size(); }
};

#ifndef ORDERBOOK_NO_TEST_MAIN
static void test_price_time_partial_cancel_tif() {
  OrderBook b;
  assert(b.add({1,Side::Sell,101,5}).resting==5);
  assert(b.add({2,Side::Sell,101,7}).resting==7);
  auto r=b.add({3,Side::Buy,101,8});
  assert(r.filled==8 && r.trades.size()==2);
  assert(r.trades[0].maker==1 && r.trades[0].qty==5);
  assert(r.trades[1].maker==2 && r.trades[1].qty==3);
  assert(b.cancel(2));
  assert(!b.cancel(2));
  auto fok=b.add({4,Side::Buy,100,1},Tif::FOK);
  assert(!fok.accepted);
  auto ioc=b.add({5,Side::Buy,101,20},Tif::IOC);
  assert(ioc.accepted && ioc.resting==0);
  assert(b.uncrossed());
}
int main() { test_price_time_partial_cancel_tif(); std::cout << "PASS matching-engine unit tests\n"; }
#endif
