#pragma once

namespace hft {

enum class Side {
    Buy,
    Sell
};

enum class OrderType {
    Limit,
    Market
};

enum class CommandType {
    New,
    Cancel,
    Modify
};

}  // namespace hft
