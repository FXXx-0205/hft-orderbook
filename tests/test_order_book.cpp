#include "order_book.h"
#include "order.h"
#include "types.h"
#include <cassert>
#include <cstdio>
#include <vector>

#define ASSERT(x) do { if (!(x)) { std::fprintf(stderr, "FAIL: %s\n", #x); return 1; } } while(0)

int main() {
    hft::OrderBook book;
    uint64_t ts = 1;

    // 1. 基础挂单：插入买单后 best bid 正确
    {
        hft::Order buy;
        buy.order_id = 1;
        buy.side = hft::Side::Buy;
        buy.type = hft::OrderType::Limit;
        buy.price = 10025;
        buy.quantity = 10;
        buy.timestamp = ts++;
        auto trades = book.add_order(buy);
        ASSERT(trades.empty());
        auto best = book.best_bid();
        ASSERT(best && *best == 10025);
        ASSERT(book.best_ask() == std::nullopt);
    }

    // 2. 插入卖单后 best ask 正确
    {
        hft::Order sell;
        sell.order_id = 2;
        sell.side = hft::Side::Sell;
        sell.type = hft::OrderType::Limit;
        sell.price = 10030;
        sell.quantity = 5;
        sell.timestamp = ts++;
        book.add_order(sell);
        auto best_ask = book.best_ask();
        ASSERT(best_ask && *best_ask == 10030);
    }

    // 3. 限价单撮合：买单价格 >= best ask 时触发成交，成交价为 maker price
    {
        hft::Order buy2;
        buy2.order_id = 3;
        buy2.side = hft::Side::Buy;
        buy2.type = hft::OrderType::Limit;
        buy2.price = 10030;  // 等于 best ask
        buy2.quantity = 3;
        buy2.timestamp = ts++;
        auto trades = book.add_order(buy2);
        ASSERT(trades.size() == 1);
        ASSERT(trades[0].price == 10030);  // maker (ask) price
        ASSERT(trades[0].quantity == 3);
        ASSERT(trades[0].taker_order_id == 3);
        ASSERT(trades[0].maker_order_id == 2);
    }

    // 4. 部分成交：incoming qty > maker qty
    book = hft::OrderBook();  // 重置
    {
        hft::Order sell;
        sell.order_id = 10;
        sell.side = hft::Side::Sell;
        sell.type = hft::OrderType::Limit;
        sell.price = 10020;
        sell.quantity = 5;
        sell.timestamp = ts++;
        book.add_order(sell);
        hft::Order buy;
        buy.order_id = 11;
        buy.side = hft::Side::Buy;
        buy.type = hft::OrderType::Limit;
        buy.price = 10020;
        buy.quantity = 20;  // 大于 maker
        buy.timestamp = ts++;
        auto trades = book.add_order(buy);
        ASSERT(trades.size() == 1);
        ASSERT(trades[0].quantity == 5);
        // 剩余 15 应挂入买盘
        ASSERT(book.best_bid() && *book.best_bid() == 10020);
        ASSERT(book.has_order(11));
    }

    // 5. 多个 price level：best bid/ask 正确
    book = hft::OrderBook();
    {
        hft::Order b1, b2, b3;
        b1.order_id = 1; b1.side = hft::Side::Buy; b1.type = hft::OrderType::Limit; b1.price = 10010; b1.quantity = 1; b1.timestamp = ts++;
        b2.order_id = 2; b2.side = hft::Side::Buy; b2.type = hft::OrderType::Limit; b2.price = 10020; b2.quantity = 1; b2.timestamp = ts++;
        b3.order_id = 3; b3.side = hft::Side::Buy; b3.type = hft::OrderType::Limit; b3.price = 10015; b3.quantity = 1; b3.timestamp = ts++;
        book.add_order(b1); book.add_order(b2); book.add_order(b3);
        ASSERT(book.best_bid() && *book.best_bid() == 10020);
        hft::Order s1;
        s1.order_id = 4; s1.side = hft::Side::Sell; s1.type = hft::OrderType::Limit; s1.price = 10025; s1.quantity = 1; s1.timestamp = ts++;
        book.add_order(s1);
        ASSERT(book.best_ask() && *book.best_ask() == 10025);
    }

    // 6. 时间优先：同价位先进入的先成交
    book = hft::OrderBook();
    {
        hft::Order s1, s2;
        s1.order_id = 1; s1.side = hft::Side::Sell; s1.type = hft::OrderType::Limit; s1.price = 10000; s1.quantity = 10; s1.timestamp = ts++;
        s2.order_id = 2; s2.side = hft::Side::Sell; s2.type = hft::OrderType::Limit; s2.price = 10000; s2.quantity = 10; s2.timestamp = ts++;
        book.add_order(s1); book.add_order(s2);
        hft::Order buy;
        buy.order_id = 3; buy.side = hft::Side::Buy; buy.type = hft::OrderType::Limit; buy.price = 10000; buy.quantity = 15; buy.timestamp = ts++;
        auto trades = book.add_order(buy);
        ASSERT(trades.size() == 2);  // 先吃 10 再吃 5
        ASSERT(trades[0].maker_order_id == 1 && trades[0].quantity == 10);
        ASSERT(trades[1].maker_order_id == 2 && trades[1].quantity == 5);
    }

    // 7. 撤单：存在则成功，不存在则失败
    book = hft::OrderBook();
    {
        hft::Order o;
        o.order_id = 100; o.side = hft::Side::Buy; o.type = hft::OrderType::Limit; o.price = 10000; o.quantity = 1; o.timestamp = ts++;
        book.add_order(o);
        ASSERT(book.has_order(100));
        ASSERT(book.cancel_order(100));
        ASSERT(!book.has_order(100));
        ASSERT(!book.cancel_order(100));
        ASSERT(!book.cancel_order(999));
    }

    // 8. 改单：修改价格/数量后生效，timestamp 更新
    book = hft::OrderBook();
    {
        hft::Order o;
        o.order_id = 200; o.side = hft::Side::Sell; o.type = hft::OrderType::Limit; o.price = 10050; o.quantity = 10; o.timestamp = ts++;
        book.add_order(o);
        hft::ModifyRequest req;
        req.order_id = 200;
        req.new_price = 10040;
        req.new_quantity = 5;
        req.new_timestamp = ts++;
        auto trades = book.modify_order(req);
        ASSERT(book.has_order(200));
        auto levels = book.get_ask_levels(5);
        ASSERT(!levels.empty());
        ASSERT(levels[0].price == 10040);
        ASSERT(levels[0].total_quantity == 5);
    }

    // 9. 市价单：吃掉对手盘，剩余不入簿
    book = hft::OrderBook();
    {
        hft::Order sell;
        sell.order_id = 1; sell.side = hft::Side::Sell; sell.type = hft::OrderType::Limit; sell.price = 10000; sell.quantity = 5; sell.timestamp = ts++;
        book.add_order(sell);
        hft::Order market_buy;
        market_buy.order_id = 2; market_buy.side = hft::Side::Buy; market_buy.type = hft::OrderType::Market; market_buy.price = 0; market_buy.quantity = 20; market_buy.timestamp = ts++;
        auto trades = book.add_order(market_buy);
        ASSERT(trades.size() == 1);
        ASSERT(trades[0].quantity == 5);
        ASSERT(!book.has_order(2));  // 市价单剩余不入簿
        ASSERT(book.best_ask() == std::nullopt);
    }

    std::fprintf(stderr, "test_order_book: all passed\n");
    return 0;
}
