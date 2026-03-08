# 上传到 GitHub 步骤

## 当前进度
- [x] 已创建 `.gitignore`
- [x] 已初始化 Git 仓库
- [x] 已暂存所有源代码文件
- [ ] 需配置 Git 用户信息并提交
- [ ] 需在 GitHub 创建仓库并推送

---

## 第一步：配置 Git 用户信息（只需做一次）

在终端执行（将邮箱和名字替换成你自己的）：

```bash
git config --global user.email "你的GitHub邮箱@example.com"
git config --global user.name "你的GitHub用户名或昵称"
```

---

## 第二步：完成首次提交

```bash
cd /Users/fangxixix/Documents/hft-orderbook
git commit -m "Initial commit: HFT Order Book & Matching Engine MVP"
```

---

## 第三步：在 GitHub 创建新仓库

1. 打开 https://github.com/new
2. 仓库名建议：`hft-orderbook`
3. 选择 **Public**
4. **不要**勾选 “Add a README”（本地已有）
5. 点击 **Create repository**

---

## 第四步：推送代码

创建仓库后，GitHub 会显示命令。或直接执行（将 `YOUR_USERNAME` 替换成你的 GitHub 用户名）：

```bash
cd /Users/fangxixix/Documents/hft-orderbook
git remote add origin https://github.com/YOUR_USERNAME/hft-orderbook.git
git branch -M main
git push -u origin main
```

若使用 SSH：

```bash
git remote add origin git@github.com:YOUR_USERNAME/hft-orderbook.git
git push -u origin main
```

---

完成以上步骤后，代码就会出现在你的 GitHub 仓库中。
