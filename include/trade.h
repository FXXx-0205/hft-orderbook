#pragma once

#include <cstdint>

namespace hft {

struct Trade {
    uint64_t trade_id;
    uint64_t taker_order_id;
    uint64_t maker_order_id;
    int64_t price;
    uint64_t quantity;
    uint64_t timestamp;
};

struct PriceLevelSnapshot {
    int64_t price;
    uint64_t total_quantity;
    uint64_t order_count;
};

}  // namespace hft
