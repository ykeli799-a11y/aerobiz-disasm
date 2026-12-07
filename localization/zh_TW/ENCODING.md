# 繁體中文字型與字串格式

- ASCII、printf 格式參數及明確控制序列維持原樣。
- 繁體中文字從 Big5 可表示的字元集合中排序，建置時配置連續 glyph ID。Big5 bytes 本身不直接寫入遊戲文字。
- 遊戲文字使用自訂雙位元組碼 `$8140 + glyph_id`；字型資料與文字編碼必須使用同一份 glyph index。
- 原版繪製器位於 `$0FD000`，讀取 `$0C2000` 的 16×16、1bpp 字型資料。
- 每字 32 bytes，依 16 條 scanlines 順序儲存，每列 2 bytes、大端序；不可重排成四個 8×8 tile。
- 舊字串位址範圍 `$03E1AC-$0463FF` 透過 `$0D0000` pointer map 轉址至 `$0E1000` 的新文字 blob。
- `$0B7550` 提供指標轉址與原版繪製器包裝；`$0B8000` 放置路線資訊面板寬字型輔助程式。

## ROM 資料配置

| 位址 | 內容 |
|---|---|
| `$0B7550` | 字串指標轉址及繪製器包裝 |
| `$0B8000` | 路線面板寬字型輔助程式 |
| `$0C2000` | 16×16 1bpp 字型資料 |
| `$0D0000` | 舊字串位址轉址表 |
| `$0E1000` | 重新編碼文字 blob |
| `$0FD000` | 原版 16×16 中文繪製器 |

## 建置

CI 使用 AR PL UMing（Arphic Public License）字型：

```bash
sudo apt-get install -y build-essential git python3-pil fonts-arphic-uming
make all
```

若本機字型路徑不同，可指定 `CJK_FONT=/path/to/uming.ttc`。正式發行時需保留字型授權資訊。