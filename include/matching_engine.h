#pragma once

#include "order.h"
#include "order_book.h"
#include "trade.h"
#include <vector>

namespace hft {

class MatchingEngine {
public:
    std::vector<Trade> submit_order(const Order& order);
    bool cancel_order(uint64_t order_id);
    std::vector<Trade> modify_order(const ModifyRequest& req);

    void print_top_of_book() const;
    void print_book(size_t depth) const;

    size_t total_active_orders() const { return book_.total_active_orders(); }

private:
    OrderBook book_;
};

}  // namespace hft
