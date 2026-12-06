#define ORDERBOOK_NO_TEST_MAIN
#include "main.cpp"
#include <chrono>
#include <iostream>
int main() {
  constexpr std::uint64_t N=500000;
  OrderBook book;
  auto start=std::chrono::steady_clock::now();
  std::uint64_t accepted=0;
  for(std::uint64_t i=1;i<=N;i++) {
    Side side=(i%2)?Side::Buy:Side::Sell;
    auto r=book.add({i,side,static_cast<Price>(100+(i%4)),1},Tif::GTC);
    accepted+=r.accepted;
    if(i%3==0) book.cancel(i-2);
  }
  auto end=std::chrono::steady_clock::now();
  double sec=std::chrono::duration<double>(end-start).count();
  std::cout << "ops="<<N<<" accepted="<<accepted<<" seconds="<<sec<<" ops_per_sec="<<(N/sec)<<" live="<<book.live_orders()<<"\n";
}
