#pragma once

#include "order.h"
#include <cstdint>
#include <random>
#include <vector>

namespace hft {

class MatchingEngine;

class Simulator {
public:
    explicit Simulator(uint64_t seed = 42);

    Order random_limit_order(uint64_t order_id, uint64_t timestamp);
    Order random_market_order(uint64_t order_id, uint64_t timestamp);
    ModifyRequest random_modify(uint64_t timestamp);
    uint64_t random_existing_order_id() const;

    void register_order_id(uint64_t order_id);
    void unregister_order_id(uint64_t order_id);
    size_t live_order_count() const { return live_order_ids_.size(); }

private:
    mutable std::mt19937_64 rng_;
    std::vector<uint64_t> live_order_ids_;
    static constexpr int64_t BASE_PRICE = 10000;
    static constexpr int64_t PRICE_SPREAD = 50;
    static constexpr uint64_t MIN_QTY = 1;
    static constexpr uint64_t MAX_QTY = 100;
};

}  // namespace hft
