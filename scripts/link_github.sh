#!/usr/bin/env bash
# 将本地项目链接到你的 GitHub 账户
# 用法: ./scripts/link_github.sh <你的GitHub用户名>
# 示例: ./scripts/link_github.sh fangxixix

set -e
cd "$(dirname "$0")/.."

GITHUB_USER="${1:?请提供 GitHub 用户名，例如: ./scripts/link_github.sh your_username}"

echo "========== 链接到 GitHub 账户: $GITHUB_USER =========="

# 1. 配置 Git 用户信息（本地仓库）
git config user.name "$GITHUB_USER"
git config user.email "${GITHUB_USER}@users.noreply.github.com"
echo "✓ Git 用户已配置: $GITHUB_USER <${GITHUB_USER}@users.noreply.github.com>"

# 2. 添加或更新 remote
if git remote get-url origin &>/dev/null; then
  git remote set-url origin "https://github.com/${GITHUB_USER}/hft-orderbook.git"
  echo "✓ Remote origin 已更新"
else
  git remote add origin "https://github.com/${GITHUB_USER}/hft-orderbook.git"
  echo "✓ Remote origin 已添加"
fi

echo ""
echo "========== 链接完成 =========="
echo "仓库地址: https://github.com/${GITHUB_USER}/hft-orderbook"
echo ""
echo "下一步："
echo "1. 在 GitHub 创建仓库: https://github.com/new (仓库名: hft-orderbook，不要勾选 README)"
echo "2. 完成提交并推送: git add -A && git commit -m 'Initial commit' && git push -u origin main"
echo "   (若已有提交则直接: git push -u origin main)"
