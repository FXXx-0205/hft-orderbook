#include "simulator.h"
#include "types.h"
#include <algorithm>
#include <random>

namespace hft {

Simulator::Simulator(uint64_t seed) : rng_(seed) {}

Order Simulator::random_limit_order(uint64_t order_id, uint64_t timestamp) {
    std::uniform_int_distribution<int> side_dist(0, 1);
    std::uniform_int_distribution<int64_t> price_dist(BASE_PRICE - PRICE_SPREAD, BASE_PRICE + PRICE_SPREAD);
    std::uniform_int_distribution<uint64_t> qty_dist(MIN_QTY, MAX_QTY);
    Order o;
    o.order_id = order_id;
    o.side = side_dist(rng_) == 0 ? Side::Buy : Side::Sell;
    o.type = OrderType::Limit;
    o.price = price_dist(rng_);
    o.quantity = qty_dist(rng_);
    o.timestamp = timestamp;
    return o;
}

Order Simulator::random_market_order(uint64_t order_id, uint64_t timestamp) {
    std::uniform_int_distribution<int> side_dist(0, 1);
    std::uniform_int_distribution<uint64_t> qty_dist(MIN_QTY, MAX_QTY);
    Order o;
    o.order_id = order_id;
    o.side = side_dist(rng_) == 0 ? Side::Buy : Side::Sell;
    o.type = OrderType::Market;
    o.price = 0;  // 由 OrderBook 内部替换为 MARKET_BUY/SELL
    o.quantity = qty_dist(rng_);
    o.timestamp = timestamp;
    return o;
}

ModifyRequest Simulator::random_modify(uint64_t timestamp) {
    ModifyRequest req;
    req.order_id = random_existing_order_id();
    std::uniform_int_distribution<int64_t> price_dist(BASE_PRICE - PRICE_SPREAD, BASE_PRICE + PRICE_SPREAD);
    std::uniform_int_distribution<uint64_t> qty_dist(MIN_QTY, MAX_QTY);
    req.new_price = price_dist(rng_);
    req.new_quantity = qty_dist(rng_);
    req.new_timestamp = timestamp;
    return req;
}

uint64_t Simulator::random_existing_order_id() const {
    if (live_order_ids_.empty()) return 0;
    std::uniform_int_distribution<size_t> dist(0, live_order_ids_.size() - 1);
    return live_order_ids_[dist(rng_)];
}

void Simulator::register_order_id(uint64_t order_id) {
    live_order_ids_.push_back(order_id);
}

void Simulator::unregister_order_id(uint64_t order_id) {
    auto it = std::find(live_order_ids_.begin(), live_order_ids_.end(), order_id);
    if (it != live_order_ids_.end())
        live_order_ids_.erase(it);
}

}  // namespace hft
