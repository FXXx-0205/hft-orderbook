# High-Performance Limit Order Book Simulator

## Overview

A low-latency **Limit Order Book and Matching Engine** implemented in C++17.

The system simulates core exchange infrastructure including price-time priority matching, order book management, and trade generation.

Designed to demonstrate **systems programming, data structure design, and high-throughput event processing**.

**Key Features**

- Price-time priority matching
- Limit / market orders
- Cancel / modify support
- Partial fills
- Order book snapshot
- Unit tested matching logic
- Benchmark with 1M orders

**Performance Benchmark**

- 1,000,000 orders processed
- 2.33 µs average latency per order
- 428,938 orders/sec throughput

---

## Architecture

```
           Client Orders
                │
                ▼
        Matching Engine
                │
                ▼
          Limit Order Book
        (price-time priority)
                │
                ▼
          Trade Generation
```

Core components:

**Order Entry → Matching Engine → Limit Order Book → Trade Output**

The matching engine processes incoming orders sequentially and interacts with the order book to execute trades according to **price-time priority**.

---

## Performance Benchmark

**Test environment**

- C++17
- Single process
- Synthetic random order flow

**Results**

| Metric | Value |
|--------|-------|
| Orders processed | 1,000,000 |
| Trades generated | 800,817 |
| Average latency | **2.33 µs/order** |
| Throughput | **428,938 orders/sec** |
| Active orders | 35,726 |
| Total runtime | 2.33 s |

*Latency is measured as average processing time per order under a synthetic random order workload.*

Run: `./build/orderbook_benchmark`

---

## 目录 | Table of Contents

- [功能特性 | Features](#功能特性--features)
- [核心数据结构 | Core Data Structures](#核心数据结构--core-data-structures)
- [构建 | Build](#构建--build)
- [使用方法 | Usage](#使用方法--usage)
- [命令行接口说明 | CLI Reference](#命令行接口说明--cli-reference)
- [测试 | Tests](#测试--tests)
- [项目结构 | Project Structure](#项目结构--project-structure)
- [设计说明 | Design Notes](#设计说明--design-notes)

---

## 功能特性 | Features

### 中文

| 功能 | 说明 |
|------|------|
| **限价单（Limit Order）** | 指定价格和数量。若当前对手盘有可成交价格则立即撮合；未成交部分挂入订单簿，按价格优先、时间优先排队。 |
| **市价单（Market Order）** | 不指定价格。买市价单按当前最优卖价依次成交，卖市价单按当前最优买价依次成交；未成交部分**直接取消，不挂入订单簿**。 |
| **撤单（Cancel）** | 根据 `order_id` 从订单簿中移除该订单。若订单不存在则返回失败。 |
| **改单（Modify）** | 修改价格或数量时视为「先撤单再下新单」：原订单撤销，同 `order_id` 的新订单以新价格、新数量、新时间戳挂入，可能触发新的撮合。 |
| **撮合规则** | **价格优先**：买价高优先、卖价低优先；**时间优先**：同价位先下单的先成交。**成交价**取被动单（maker）价格。 |
| **部分成交** | 支持主动单与多笔被动单部分成交；同一价格档位内按 FIFO 依次成交。 |
| **订单簿快照** | 可查询指定深度的买卖盘档位（价格、总数量、订单数）。 |
| **单元测试** | 覆盖：基础挂单、限价撮合、部分成交、多档位、时间优先、撤单、改单、市价单行为。 |

### English

| Feature | Description |
|---------|-------------|
| **Limit Order** | Specify price and quantity. Matches immediately against the opposite book when possible; remainder rests in the book with price-time priority. |
| **Market Order** | No price. Buy market matches against best ask(s), sell market against best bid(s). Unfilled remainder is **cancelled, not rested**. |
| **Cancel** | Remove an order by `order_id`. Returns failure if the order does not exist. |
| **Modify** | Treated as cancel + new order: old order is removed, new order with same `order_id` is submitted with new price, quantity, and timestamp; may trigger new matches. |
| **Matching** | **Price priority**: higher bid / lower ask first. **Time priority**: same price level, first in first out. **Trade price** is the maker (resting) order price. |
| **Partial fill** | Incoming order can match against multiple resting orders; within a price level, FIFO. |
| **Book snapshot** | Query bid/ask levels by depth (price, total quantity, order count). |
| **Unit tests** | Covers: insert, limit matching, partial fill, multiple levels, time priority, cancel, modify, market order behaviour. |

---

## 核心数据结构 | Core Data Structures

The order book is implemented using **ordered price levels with FIFO execution within each level**.

This design provides:

- O(log N) price level lookup
- O(1) order insertion/removal within a level
- O(1) order lookup for cancel/modify

### 中文

- **买卖盘**：`std::map<价格, std::list<Order>>`
  - 买盘按价格**降序**（`std::greater`），最优买价在 `begin()`。
  - 卖盘按价格**升序**（`std::less`），最优卖价在 `begin()`。
- **同价位**：`std::list<Order>`，尾插、头出，保证同一价格档内 **FIFO**。
- **订单索引**：`std::unordered_map<order_id, OrderLocation>`，保存订单所在档位和迭代器，支持 **O(1)** 撤单与改单查找。
- **成交记录**：`Trade` 含 trade_id、taker/maker order_id、价格、数量、时间戳。

### English

- **Bids/Asks**: `std::map<price, std::list<Order>>`
  - Bids: `std::greater` (best bid at `begin()`).
  - Asks: `std::less` (best ask at `begin()`).
- **Same price level**: `std::list<Order>`, push back, pop front, **FIFO** within level.
- **Order index**: `std::unordered_map<order_id, OrderLocation>` for O(1) cancel/modify lookup.
- **Trades**: `Trade` holds trade_id, taker/maker order_id, price, quantity, timestamp.

---

## 构建 | Build

### 使用 CMake（推荐 | Recommended）

```bash
cd hft-orderbook
mkdir -p build && cd build
cmake ..
cmake --build .
```

生成的可执行文件在 `build/` 下：

- `orderbook_app` — 交互式 CLI
- `orderbook_benchmark` — 性能测试
- `orderbook_test_order_book` — 订单簿单元测试
- `orderbook_test_matching` — 撮合引擎单元测试

### 无 CMake 时手动编译 | Manual build (without CMake)

```bash
# 编译库 | Build library
g++ -std=c++17 -I include -c src/order_book.cpp -o build/order_book.o
g++ -std=c++17 -I include -c src/matching_engine.cpp -o build/matching_engine.o
g++ -std=c++17 -I include -c src/simulator.cpp -o build/simulator.o

# 链接可执行文件 | Link executables
g++ -std=c++17 -I include -o build/orderbook_app src/main.cpp build/*.o
g++ -std=c++17 -I include -o build/orderbook_benchmark benchmark/benchmark.cpp build/*.o
g++ -std=c++17 -I include -o build/orderbook_test_order_book tests/test_order_book.cpp build/*.o
g++ -std=c++17 -I include -o build/orderbook_test_matching tests/test_matching.cpp build/*.o
```

要求 | Requirement: **C++17** 或更高 | or later.

---

## 使用方法 | Usage

### 1. 交互式命令行 | Interactive CLI

```bash
./build/orderbook_app
```

启动后按提示输入命令，见下方 [CLI 参考](#命令行接口说明--cli-reference)。

### 2. 运行单元测试 | Run unit tests

```bash
./build/orderbook_test_order_book
./build/orderbook_test_matching
```

全部通过会输出 `all passed`。

### 3. 运行 Benchmark | Run benchmark

```bash
./build/orderbook_benchmark
```

---

## 命令行接口说明 | CLI Reference

### 价格与数量 | Price and quantity

- **价格**：使用**整数**表示，例如 `10025` 表示 100.25（精度按项目约定，如 0.01）。
- **数量**：正整数。
- **Price**: Integer only (e.g. `10025` = 100.25). **Quantity**: Positive integer.

### 命令列表 | Commands

| 命令 Command | 格式 Format | 说明 Description |
|-------------|-------------|------------------|
| 限价买单 | `NEW LIMIT BUY <price> <qty>` | 下限价买单。Limit buy at given price. |
| 限价卖单 | `NEW LIMIT SELL <price> <qty>` | 下限价卖单。Limit sell at given price. |
| 市价买单 | `NEW MARKET BUY <qty>` | 市价买入，未成交部分取消。Market buy; unfilled cancelled. |
| 市价卖单 | `NEW MARKET SELL <qty>` | 市价卖出，未成交部分取消。Market sell; unfilled cancelled. |
| 撤单 | `CANCEL <order_id>` | 撤销指定订单。Cancel order by ID. |
| 改单 | `MODIFY <order_id> <new_price> <new_qty>` | 改价/改量（撤单+新单）。Modify price/qty (cancel + new order). |
| 订单簿 | `BOOK` 或 `BOOK <depth>` | 打印买卖盘，默认 10 档。Print book; default depth 10. |
| 最优价 | `TOP` | 打印当前最优买价和最优卖价。Print best bid and best ask. |
| 退出 | `EXIT` | 退出程序。Exit. |

### 示例会话 | Example session

```
> NEW LIMIT BUY 10000 100
Order 1 submitted.

> NEW LIMIT SELL 10000 50
TRADE id=1 taker=2 maker=1 price=10000 qty=50
Order 2 submitted.

> TOP
Best Bid: 10000
Best Ask: (none)

> BOOK 5
--- Order Book (depth=5) ---
Side              Price      Qty
------------------------------
------------------------------
BID               10000       50
------------------------------

> EXIT
```

---

## 测试 | Tests

### 单元测试覆盖 | Test coverage

- 插入买单/卖单后 best bid / best ask 正确
- 限价单与对手盘撮合，成交价为 maker 价格
- 部分成交（incoming > maker 或 < maker）
- 多档位下最优价正确
- 同价位时间优先（FIFO）
- 撤单存在/不存在
- 改单后价格与数量更新
- 市价单未成交部分不入簿

### Benchmark 工作负载 | Workload

随机订单流：约 70% 限价单、15% 市价单、10% 撤单、5% 改单；买卖各半；价格围绕基准波动，数量在给定范围内随机。

---

## 项目结构 | Project Structure

```
hft-orderbook/
├── CMakeLists.txt
├── README.md
├── include/              # 头文件 | Headers
│   ├── types.h           # Side, OrderType, CommandType
│   ├── order.h           # Order, ModifyRequest
│   ├── trade.h           # Trade, PriceLevelSnapshot
│   ├── order_book.h      # OrderBook
│   ├── matching_engine.h # MatchingEngine
│   └── simulator.h       # Simulator (random order flow)
├── src/
│   ├── order_book.cpp
│   ├── matching_engine.cpp
│   ├── simulator.cpp
│   └── main.cpp          # CLI entry
├── tests/
│   ├── test_order_book.cpp
│   └── test_matching.cpp
├── benchmark/
│   └── benchmark.cpp
└── scripts/
    └── sample_orders.txt # 示例命令 | Sample commands
```

---

## 设计说明 | Design Notes

### 中文

- **优点**：结构清晰、模块化、易测试、严格按价格优先与时间优先，便于扩展。
- **局限**：使用 `std::map` + `std::list`，非极致低延迟；单线程；无 NUMA/内存池；无 lock-free、无持久化与恢复。
- **可选优化方向**：内存池/arena、flat hash、intrusive list、ring buffer/lock-free queue、多品种、历史回放、延迟分位数（p50/p95/p99）等。

### English

- **Pros**: Clear structure, modular, testable, strict price-time priority, extensible.
- **Limitations**: `std::map` + `std::list` (not ultra-low-latency); single-threaded; no NUMA/memory pool; no lock-free or persistence.
- **Possible improvements**: Memory pool/arena, flat hash, intrusive list, ring buffer/lock-free queue, multi-symbol, replay, latency percentiles (p50/p95/p99), etc.
