#include "order_book.h"
#include <algorithm>
#include <cstdint>

namespace hft {

namespace {

constexpr int64_t MARKET_BUY_PRICE = INT64_MAX;   // 市价买单用极高价
constexpr int64_t MARKET_SELL_PRICE = 0;          // 市价卖单用 0

}  // namespace

std::optional<int64_t> OrderBook::best_bid() const {
    if (bids_.empty()) return std::nullopt;
    return bids_.begin()->first;
}

std::optional<int64_t> OrderBook::best_ask() const {
    if (asks_.empty()) return std::nullopt;
    return asks_.begin()->first;
}

std::vector<PriceLevelSnapshot> OrderBook::get_bid_levels(size_t depth) const {
    std::vector<PriceLevelSnapshot> result;
    size_t count = 0;
    for (const auto& [price, list] : bids_) {
        if (count >= depth) break;
        uint64_t total_qty = 0;
        for (const auto& o : list) total_qty += o.quantity;
        result.push_back({price, total_qty, static_cast<uint64_t>(list.size())});
        ++count;
    }
    return result;
}

std::vector<PriceLevelSnapshot> OrderBook::get_ask_levels(size_t depth) const {
    std::vector<PriceLevelSnapshot> result;
    size_t count = 0;
    for (const auto& [price, list] : asks_) {
        if (count >= depth) break;
        uint64_t total_qty = 0;
        for (const auto& o : list) total_qty += o.quantity;
        result.push_back({price, total_qty, static_cast<uint64_t>(list.size())});
        ++count;
    }
    return result;
}

size_t OrderBook::total_active_orders() const {
    return order_index_.size();
}

bool OrderBook::has_order(uint64_t order_id) const {
    return order_index_.count(order_id) != 0;
}

void OrderBook::add_resting_order(const Order& order) {
    if (order.side == Side::Buy) {
        auto& list = bids_[order.price];
        list.push_back(order);
        auto it = std::prev(list.end());
        order_index_[order.order_id] = {Side::Buy, order.price, it};
    } else {
        auto& list = asks_[order.price];
        list.push_back(order);
        auto it = std::prev(list.end());
        order_index_[order.order_id] = {Side::Sell, order.price, it};
    }
}

Trade OrderBook::make_trade(uint64_t taker_order_id, uint64_t maker_order_id,
                            int64_t price, uint64_t quantity, uint64_t timestamp) {
    return Trade{
        next_trade_id_++,
        taker_order_id,
        maker_order_id,
        price,
        quantity,
        timestamp
    };
}

void OrderBook::remove_order_by_location(uint64_t order_id, const OrderLocation& loc) {
    if (loc.side == Side::Buy) {
        auto it = bids_.find(loc.price);
        if (it != bids_.end()) {
            it->second.erase(loc.order_it);
            if (it->second.empty())
                bids_.erase(it);
        }
    } else {
        auto it = asks_.find(loc.price);
        if (it != asks_.end()) {
            it->second.erase(loc.order_it);
            if (it->second.empty())
                asks_.erase(it);
        }
    }
    order_index_.erase(order_id);
}

std::vector<Trade> OrderBook::match_buy_order(Order incoming) {
    std::vector<Trade> trades;
    const int64_t buy_price = incoming.price;  // 限价单最高买价；市价单为 MARKET_BUY_PRICE

    while (incoming.quantity > 0 && !asks_.empty()) {
        auto& best_ask_level = asks_.begin()->second;
        int64_t ask_price = asks_.begin()->first;

        // 限价单：买价低于最优卖价则不能继续成交
        if (incoming.type == OrderType::Limit && buy_price < ask_price)
            break;

        Order& maker = best_ask_level.front();
        uint64_t fill_qty = std::min(incoming.quantity, maker.quantity);
        int64_t trade_price = maker.price;  // 成交价取 maker 价格

        trades.push_back(make_trade(incoming.order_id, maker.order_id,
                                    trade_price, fill_qty, incoming.timestamp));

        incoming.quantity -= fill_qty;
        maker.quantity -= fill_qty;

        if (maker.quantity == 0) {
            order_index_.erase(maker.order_id);
            best_ask_level.pop_front();
            if (best_ask_level.empty())
                asks_.erase(asks_.begin());
        }
        if (incoming.quantity == 0) break;
    }

    // 市价单剩余不入簿；限价单剩余挂簿
    if (incoming.quantity > 0 && incoming.type == OrderType::Limit) {
        incoming.price = buy_price;
        add_resting_order(incoming);
    }
    return trades;
}

std::vector<Trade> OrderBook::match_sell_order(Order incoming) {
    std::vector<Trade> trades;
    const int64_t sell_price = incoming.price;  // 限价单最低卖价；市价单为 MARKET_SELL_PRICE

    while (incoming.quantity > 0 && !bids_.empty()) {
        auto& best_bid_level = bids_.begin()->second;
        int64_t bid_price = bids_.begin()->first;

        // 限价单：卖价高于最优买价则不能继续成交
        if (incoming.type == OrderType::Limit && sell_price > bid_price)
            break;

        Order& maker = best_bid_level.front();
        uint64_t fill_qty = std::min(incoming.quantity, maker.quantity);
        int64_t trade_price = maker.price;

        trades.push_back(make_trade(incoming.order_id, maker.order_id,
                                    trade_price, fill_qty, incoming.timestamp));

        incoming.quantity -= fill_qty;
        maker.quantity -= fill_qty;

        if (maker.quantity == 0) {
            order_index_.erase(maker.order_id);
            best_bid_level.pop_front();
            if (best_bid_level.empty())
                bids_.erase(bids_.begin());
        }
        if (incoming.quantity == 0) break;
    }

    if (incoming.quantity > 0 && incoming.type == OrderType::Limit) {
        incoming.price = sell_price;
        add_resting_order(incoming);
    }
    return trades;
}

std::vector<Trade> OrderBook::add_order(const Order& order) {
    if (order.side == Side::Buy) {
        if (order.type == OrderType::Market) {
            Order market_buy = order;
            market_buy.price = MARKET_BUY_PRICE;
            return match_buy_order(market_buy);
        }
        // 限价买单
        auto best = best_ask();
        if (!best || order.price < *best) {
            add_resting_order(order);
            return {};
        }
        return match_buy_order(order);
    } else {
        if (order.type == OrderType::Market) {
            Order market_sell = order;
            market_sell.price = MARKET_SELL_PRICE;
            return match_sell_order(market_sell);
        }
        auto best = best_bid();
        if (!best || order.price > *best) {
            add_resting_order(order);
            return {};
        }
        return match_sell_order(order);
    }
}

bool OrderBook::cancel_order(uint64_t order_id) {
    auto it = order_index_.find(order_id);
    if (it == order_index_.end()) return false;
    remove_order_by_location(order_id, it->second);
    return true;
}

std::vector<Trade> OrderBook::modify_order(const ModifyRequest& req) {
    auto it = order_index_.find(req.order_id);
    if (it == order_index_.end()) return {};

    OrderLocation loc = it->second;
    Order old_order = *loc.order_it;
    remove_order_by_location(req.order_id, loc);

    Order new_order;
    new_order.order_id = req.order_id;
    new_order.side = old_order.side;
    new_order.type = old_order.type;
    new_order.price = req.new_price;
    new_order.quantity = req.new_quantity;
    new_order.timestamp = req.new_timestamp;

    return add_order(new_order);
}

}  // namespace hft
