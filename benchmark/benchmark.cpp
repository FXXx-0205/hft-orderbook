#include "matching_engine.h"
#include "simulator.h"
#include "trade.h"
#include <chrono>
#include <cstdio>
#include <cstdint>
#include <vector>

namespace {

constexpr size_t NUM_ORDERS = 1'000'000;
constexpr double LIMIT_RATIO = 0.70;
constexpr double MARKET_RATIO = 0.15;
constexpr double CANCEL_RATIO = 0.10;
constexpr double MODIFY_RATIO = 0.05;

}  // namespace

int main() {
    hft::MatchingEngine engine;
    hft::Simulator sim(42);

    uint64_t order_id = 1;
    uint64_t timestamp = 1;
    uint64_t total_trades = 0;

    auto start = std::chrono::high_resolution_clock::now();

    for (size_t i = 0; i < NUM_ORDERS; ++i) {
        double r = static_cast<double>(sim.live_order_count() + 1) / (i + 100);
        if (r < 0) r = 0;
        unsigned which = static_cast<unsigned>(i % 100);
        if (which < 70) {
            hft::Order order = sim.random_limit_order(order_id++, timestamp++);
            auto trades = engine.submit_order(order);
            total_trades += trades.size();
            sim.register_order_id(order.order_id);
        } else if (which < 85) {
            hft::Order order = sim.random_market_order(order_id++, timestamp++);
            auto trades = engine.submit_order(order);
            total_trades += trades.size();
        } else if (which < 95) {
            if (sim.live_order_count() > 0) {
                uint64_t id = sim.random_existing_order_id();
                if (engine.cancel_order(id)) {
                    sim.unregister_order_id(id);
                }
            }
        } else {
            if (sim.live_order_count() > 0) {
                hft::ModifyRequest req = sim.random_modify(timestamp++);
                auto trades = engine.modify_order(req);
                total_trades += trades.size();
            }
        }
    }

    auto end = std::chrono::high_resolution_clock::now();
    double elapsed_s = std::chrono::duration<double>(end - start).count();
    double avg_latency_us = (elapsed_s * 1e6) / static_cast<double>(NUM_ORDERS);
    double throughput = static_cast<double>(NUM_ORDERS) / elapsed_s;

    size_t active = engine.total_active_orders();
    std::printf("Processed orders: %zu\n", NUM_ORDERS);
    std::printf("Trades generated: %lu\n", (unsigned long)total_trades);
    std::printf("Active orders: %zu\n", active);
    std::printf("Elapsed time: %.2f s\n", elapsed_s);
    std::printf("Average latency: %.2f us/order\n", avg_latency_us);
    std::printf("Throughput: %.0f orders/s\n", throughput);
    return 0;
}
