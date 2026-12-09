# Aerobiz Supersonic — 現代化重製核心

本目錄是《航空產業2》唯一的現代程式碼產品主線。專案目標與驗收規格見儲存庫根目錄的 `MODERNIZATION_PLAN_ZH_TW.md`。

## 核心原則

- 原版繁體中文版 ROM 是唯一視覺、資料、操作和規則依據。
- 以現代 C++ 核心移植原版狀態與運算；未核實的行為不得自行補造。
- 原版畫面素材、圖層與座標必須從 ROM／原版執行畫面還原。
- 核心、資料、渲染與輸入分離，方便未來修改功能和規則。

## 目前狀態

這個 C++20 核心已包含若干經反組譯確認的資料結構和計算流程，並有單元測試；但它還不是完整遊戲。每個已移植函式都必須繼續對照繁中 ROM 驗證。

早期 `web-preview/` 不屬於正式重製成果，已停止開發。其手工地圖、展示動畫和簡化面板不得作為正式素材或完成度依據。

## Build and test

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/aerobiz_modern
```

## 進行中的首要工作

先正確提取原版亞洲地圖圖塊、調色盤、tilemap 和覆蓋層，再建立忠實的現代渲染；同時以原版反組譯證據逐步移植遊戲規則。不得以通用亞洲地圖或自創玩法取代原版。
