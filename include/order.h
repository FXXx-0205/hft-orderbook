#pragma once

#include "types.h"
#include <cstdint>

namespace hft {

struct Order {
    uint64_t order_id;
    Side side;
    OrderType type;
    int64_t price;   // 整数价格，如 10025 = 100.25
    uint64_t quantity;
    uint64_t timestamp;
};

struct ModifyRequest {
    uint64_t order_id;
    int64_t new_price;
    uint64_t new_quantity;
    uint64_t new_timestamp;
};

}  // namespace hft
