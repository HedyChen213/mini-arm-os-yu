# 執行專案說明
## 一、設定 QEMU（只影響目前 terminal）
讓系統知道要用 STM32 專用的 QEMU（不影響其他專案）：
export PATH=~/workspace/qemu_stm32/arm-softmmu:$PATH

確認：
which qemu-system-arm

輸出應該類似：
/home/yu/workspace/qemu_stm32/arm-softmmu/qemu-system-arm

## 二、進入 mini-arm-os 專案
### 1. 進入章節:
cd 00-HelloWorld

### 2. 編譯程式:
make

若之前有修改程式碼，建議先：
make clean
make

### 3. 使用 QEMU 執行
make qemu


## 三、QEMU 執行時的操作說明（非常重要）
查看 UART 輸出（程式 printf / puts）

QEMU 預設把輸出放在 serial console：
Ctrl + Alt + 2 → 切換到 UART（serial0）
Ctrl + Alt + 1 → 切回 QEMU monitor

## 四、結束執行 關閉 QEMU 視窗
直接關閉視窗 或 在 terminal 中按：Ctrl + C

## 五、常見問題排查（每次執行時）
1️⃣ 找不到 qemu-system-arm
錯誤：
qemu-system-arm: command not found

解法：
export PATH=~/workspace/qemu_stm32/arm-softmmu:$PATH

2️⃣ QEMU 有跑但沒任何輸出
切換到 UART：
Ctrl + Alt + 2

3️⃣ 想確認 STM32 machine 是否存在
qemu-system-arm -M help | grep stm32

# git 日常開發工作流程（你每次做事照這套）
## 1. 更新上游最新內容（可選，但建議常做）
git fetch upstream
git checkout master   # 或 main
git merge upstream/master   # 或 upstream/main
git push origin master       # 或 main

## 2. 然後推回你的 fork：
先看你現在分支叫什麼：
git branch --show-current

假設回傳是 master，就：
git push -u origin master

## 3. 在自己的分支開發
git checkout -b lab/00-helloworld
### 修改程式...
git status
git add <檔案>  or git add .
git commit -m "Complete 00-HelloWorld"

### 查看commit紀錄
git log --oneline --decorate --graph --all

git push -u origin lab/00-helloworld
