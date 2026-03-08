#include "matching_engine.h"
#include <cstdio>
#include <iostream>

namespace hft {

std::vector<Trade> MatchingEngine::submit_order(const Order& order) {
    return book_.add_order(order);
}

bool MatchingEngine::cancel_order(uint64_t order_id) {
    return book_.cancel_order(order_id);
}

std::vector<Trade> MatchingEngine::modify_order(const ModifyRequest& req) {
    return book_.modify_order(req);
}

void MatchingEngine::print_top_of_book() const {
    auto bid = book_.best_bid();
    auto ask = book_.best_ask();
    if (bid)
        std::printf("Best Bid: %ld\n", static_cast<long>(*bid));
    else
        std::printf("Best Bid: (none)\n");
    if (ask)
        std::printf("Best Ask: %ld\n", static_cast<long>(*ask));
    else
        std::printf("Best Ask: (none)\n");
}

void MatchingEngine::print_book(size_t depth) const {
    auto bids = book_.get_bid_levels(depth);
    auto asks = book_.get_ask_levels(depth);
    std::printf("--- Order Book (depth=%zu) ---\n", depth);
    std::printf("%-10s %12s %8s\n", "Side", "Price", "Qty");
    std::printf("------------------------------\n");
    for (const auto& l : asks) {
        std::printf("%-10s %12ld %8lu\n", "ASK", static_cast<long>(l.price), static_cast<unsigned long>(l.total_quantity));
    }
    std::printf("------------------------------\n");
    for (const auto& l : bids) {
        std::printf("%-10s %12ld %8lu\n", "BID", static_cast<long>(l.price), static_cast<unsigned long>(l.total_quantity));
    }
    std::printf("------------------------------\n");
}

}  // namespace hft
