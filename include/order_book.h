#pragma once

#include "order.h"
#include "trade.h"
#include "types.h"
#include <list>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>

namespace hft {

struct OrderLocation {
    Side side;
    int64_t price;
    std::list<Order>::iterator order_it;
};

class OrderBook {
public:
    std::vector<Trade> add_order(const Order& order);
    bool cancel_order(uint64_t order_id);
    std::vector<Trade> modify_order(const ModifyRequest& req);

    std::optional<int64_t> best_bid() const;
    std::optional<int64_t> best_ask() const;

    std::vector<PriceLevelSnapshot> get_bid_levels(size_t depth) const;
    std::vector<PriceLevelSnapshot> get_ask_levels(size_t depth) const;

    size_t total_active_orders() const;
    bool has_order(uint64_t order_id) const;

private:
    using OrderList = std::list<Order>;
    std::map<int64_t, OrderList, std::greater<int64_t>> bids_;
    std::map<int64_t, OrderList, std::less<int64_t>> asks_;
    std::unordered_map<uint64_t, OrderLocation> order_index_;
    uint64_t next_trade_id_ = 1;

    void add_resting_order(const Order& order);
    std::vector<Trade> match_buy_order(Order incoming);
    std::vector<Trade> match_sell_order(Order incoming);
    Trade make_trade(uint64_t taker_order_id, uint64_t maker_order_id,
                     int64_t price, uint64_t quantity, uint64_t timestamp);
    void remove_order_by_location(uint64_t order_id, const OrderLocation& loc);
};

}  // namespace hft
