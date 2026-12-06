# 繁體中文字型與文字顯示分析

## 已加入的執行時方案

本分支已加入 Big5 文字顯示與字串轉址實作，目標是保留原始英文 ROM 區與所有既有指標，不把 UTF-8 直接塞進原本的 ASCII 字串空間。

### ROM 資料配置

| ROM 位址 | 內容 |
|---|---|
| `$0B7550` | `TranslateStringPointer`、`RenderChineseGlyph` 執行碼 |
| `$0B8000` | Big5 合法碼位至 glyph ID 查表（27,946 bytes） |
| `$0C0000` | 924 個 8×8、Genesis 4bpp planar 字形圖塊（29,568 bytes） |
| `$0C8000` | 原字串位址至新字串指標表（66,728 bytes） |
| `$0E0000` | 1,419 條重新編碼的文字字串（目前 23,442 bytes） |

### 文字編碼及繪製

- ASCII、printf 格式參數及控制序列維持原樣。
- 繁體中文字以 Big5 雙位元組儲存。
- `Vsprintf` 在讀取格式字串前轉址；`CountFormatChars` 也會轉址 `%s` 字串參數，並把 Big5 雙位元組計為一個字元。
- `RenderTextBlock` 遇到 Big5 lead byte 時呼叫 `RenderChineseGlyph`。
- Big5 查表取得字形 ID；執行時將字形載入 64 格循環 VRAM 快取。
- 快取使用 tile `$0040-$007F`（VRAM `$0800-$0FFF`）；RAM 快取表位於 `$FFB000-$FFB080`。
- 原始字串位址範圍 `$03E1AC-$0463FF` 由轉址表映射至新文字區，原字串及原指標表不需覆寫。

## 建置驗證狀態

- 翻譯 CSV：1,419 條，格式參數檢查通過。
- Big5 字形：924 個，Big5 查表及 tile 資料已可產生。
- 重新定位字串：1,419 條，指標表及文字 blob 已可產生。
- 已加入 ROM checksum 修正工具。
- VASM 組譯仍在修正原始反組譯檔中的 PC-relative jump-table 標籤；目前尚未宣告成功產生可玩的 ROM。

## 待實機／模擬器驗證

1. 確認低 VRAM tile 區域 `$0040-$007F` 在各遊戲畫面不會被其他圖形覆寫。
2. 確認字型調色盤下的字形前景色與對比。
3. 驗證多行文字、格式化參數、對話框及 64 格快取循環時畫面不會破損。
4. 在實際 ROM 組譯成功後，以 Mega Drive 模擬器測試開機、選單及遊戲流程。
