#!/usr/bin/env bash
# 全功能测试脚本 | Full functionality test
# 用法: 在项目根目录执行 ./scripts/test_all.sh 或 bash scripts/test_all.sh

set -e
cd "$(dirname "$0")/.."
BUILD_DIR="${BUILD_DIR:-build}"

echo "========== 1. 构建 | Build =========="
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"
if command -v cmake &>/dev/null; then
  cmake .. && cmake --build .
else
  echo "跳过 CMake（未安装），使用已编译产物"
fi
cd ..

echo ""
echo "========== 2. 单元测试 | Unit Tests =========="
"$BUILD_DIR/orderbook_test_order_book"
"$BUILD_DIR/orderbook_test_matching"

echo ""
echo "========== 3. Benchmark =========="
"$BUILD_DIR/orderbook_benchmark"

echo ""
echo "========== 4. CLI 全流程 | CLI Full Flow =========="
# 限价单、撮合、TOP、BOOK、市价单、撤单、改单、再次 BOOK/TOP
"$BUILD_DIR/orderbook_app" << 'CLI_EOF'
NEW LIMIT BUY 10000 100
NEW LIMIT SELL 10010 50
NEW LIMIT BUY 10010 30
TOP
BOOK 3
NEW MARKET BUY 20
CANCEL 1
NEW LIMIT SELL 10005 40
NEW LIMIT BUY 10005 10
MODIFY 5 10004 25
BOOK 3
TOP
EXIT
CLI_EOF

echo ""
echo "========== 全部通过 | All passed =========="
