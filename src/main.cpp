#include "matching_engine.h"
#include "order.h"
#include "trade.h"
#include "types.h"
#include <chrono>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

uint64_t g_order_id = 1;
uint64_t g_timestamp = 1;

bool parse_new_limit(std::istringstream& iss, hft::Side side, hft::Order& out) {
    int64_t price;
    uint64_t qty;
    if (!(iss >> price >> qty)) return false;
    out.order_id = g_order_id++;
    out.side = side;
    out.type = hft::OrderType::Limit;
    out.price = price;
    out.quantity = qty;
    out.timestamp = g_timestamp++;
    return true;
}

bool parse_new_market(std::istringstream& iss, hft::Side side, hft::Order& out) {
    uint64_t qty;
    if (!(iss >> qty)) return false;
    out.order_id = g_order_id++;
    out.side = side;
    out.type = hft::OrderType::Market;
    out.price = 0;
    out.quantity = qty;
    out.timestamp = g_timestamp++;
    return true;
}

void run_interactive() {
    hft::MatchingEngine engine;
    std::string line;
    std::printf("Order Book CLI. Commands: NEW LIMIT BUY|SELL price qty | NEW MARKET BUY|SELL qty | CANCEL id | MODIFY id price qty | BOOK [depth] | TOP | EXIT\n");

    while (true) {
        std::printf("> ");
        if (!std::getline(std::cin, line)) break;
        std::istringstream iss(line);
        std::string cmd;
        if (!(iss >> cmd)) continue;

        if (cmd == "EXIT") break;

        if (cmd == "NEW") {
            std::string type, side_str;
            if (!(iss >> type >> side_str)) {
                std::printf("Usage: NEW LIMIT BUY|SELL price qty  or  NEW MARKET BUY|SELL qty\n");
                continue;
            }
            hft::Side side = (side_str == "BUY") ? hft::Side::Buy : hft::Side::Sell;
            hft::Order order;
            if (type == "LIMIT") {
                if (!parse_new_limit(iss, side, order)) {
                    std::printf("Invalid LIMIT args: price qty\n");
                    continue;
                }
            } else if (type == "MARKET") {
                if (!parse_new_market(iss, side, order)) {
                    std::printf("Invalid MARKET args: qty\n");
                    continue;
                }
            } else {
                std::printf("Unknown type: %s\n", type.c_str());
                continue;
            }
            auto trades = engine.submit_order(order);
            for (const auto& t : trades)
                std::printf("TRADE id=%lu taker=%lu maker=%lu price=%ld qty=%lu\n",
                           (unsigned long)t.trade_id, (unsigned long)t.taker_order_id,
                           (unsigned long)t.maker_order_id, (long)t.price, (unsigned long)t.quantity);
            std::printf("Order %lu submitted.\n", (unsigned long)order.order_id);
            continue;
        }

        if (cmd == "CANCEL") {
            uint64_t id;
            if (!(iss >> id)) {
                std::printf("Usage: CANCEL order_id\n");
                continue;
            }
            bool ok = engine.cancel_order(id);
            std::printf("%s\n", ok ? "Cancel OK" : "Cancel FAIL (order not found)");
            continue;
        }

        if (cmd == "MODIFY") {
            uint64_t id;
            int64_t new_price;
            uint64_t new_qty;
            if (!(iss >> id >> new_price >> new_qty)) {
                std::printf("Usage: MODIFY order_id new_price new_qty\n");
                continue;
            }
            hft::ModifyRequest req{id, new_price, new_qty, g_timestamp++};
            auto trades = engine.modify_order(req);
            for (const auto& t : trades)
                std::printf("TRADE id=%lu taker=%lu maker=%lu price=%ld qty=%lu\n",
                           (unsigned long)t.trade_id, (unsigned long)t.taker_order_id,
                           (unsigned long)t.maker_order_id, (long)t.price, (unsigned long)t.quantity);
            std::printf("Modify OK, %zu trades\n", trades.size());
            continue;
        }

        if (cmd == "TOP") {
            engine.print_top_of_book();
            continue;
        }

        if (cmd == "BOOK") {
            size_t depth = 10;
            iss >> depth;
            engine.print_book(depth);
            continue;
        }

        std::printf("Unknown command: %s\n", cmd.c_str());
    }
}

}  // namespace

int main() {
    run_interactive();
    return 0;
}
