#include "matching_engine.h"
#include "order.h"
#include "types.h"
#include <cassert>
#include <cstdio>
#include <vector>

#define ASSERT(x) do { if (!(x)) { std::fprintf(stderr, "FAIL: %s\n", #x); return 1; } } while(0)

int main() {
    hft::MatchingEngine engine;
    uint64_t ts = 1;

    // 通过 MatchingEngine 提交订单并检查撮合与簿状态
    {
        hft::Order buy;
        buy.order_id = 1;
        buy.side = hft::Side::Buy;
        buy.type = hft::OrderType::Limit;
        buy.price = 10000;
        buy.quantity = 100;
        buy.timestamp = ts++;
        auto trades = engine.submit_order(buy);
        ASSERT(trades.empty());
        engine.print_top_of_book();  // 不崩溃即可
    }

    {
        hft::Order sell;
        sell.order_id = 2;
        sell.side = hft::Side::Sell;
        sell.type = hft::OrderType::Limit;
        sell.price = 10000;
        sell.quantity = 50;
        sell.timestamp = ts++;
        auto trades = engine.submit_order(sell);
        ASSERT(trades.size() == 1);
        ASSERT(trades[0].price == 10000);
        ASSERT(trades[0].quantity == 50);
        ASSERT(trades[0].taker_order_id == 2);
        ASSERT(trades[0].maker_order_id == 1);
    }

    ASSERT(engine.total_active_orders() == 1);  // 剩买单 1 的 50
    engine.print_book(5);

    {
        bool ok = engine.cancel_order(1);
        ASSERT(ok);
        ok = engine.cancel_order(999);
        ASSERT(!ok);
    }

    {
        hft::Order o;
        o.order_id = 10; o.side = hft::Side::Buy; o.type = hft::OrderType::Limit; o.price = 10010; o.quantity = 20; o.timestamp = ts++;
        engine.submit_order(o);
        hft::ModifyRequest req{10, 10005, 15, ts++};
        auto trades = engine.modify_order(req);
        // 改价到 10005，可能无成交
        engine.print_top_of_book();
    }

    std::fprintf(stderr, "test_matching: all passed\n");
    return 0;
}
