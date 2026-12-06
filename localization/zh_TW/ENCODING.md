# 繁體中文字型與字串格式

- ASCII 與 printf 格式參數維持原樣。
- 繁體中文字採用 Big5 雙位元組編碼。
- 68000 文字繪製器辨識 Big5 lead byte，透過 Big5 索引表取得 glyph ID。
- 每個中文字使用一個 8×8 Mega Drive 4bpp planar tile（32 bytes）。
- 字形採 64 格循環快取：tile `$0040-$007F`，VRAM 位址 `$0800-$0FFF`。
- 快取碼位表位於 RAM `$FFB000-$FFB07F`，下一個替換槽位於 `$FFB080`。
- Big5 索引表只涵蓋合法 Big5 lead/trail 範圍，大小 27,946 bytes。
- 翻譯字串另存於 ROM 空白區，舊 ROM 位址由 pointer map 轉址；不覆寫原字串池。

## ROM 資料配置

- Big5 查表：`$0B8000`
- 字形 tile：`$0C0000`
- 舊字串轉址表：`$0C8000`
- 重新編碼文字：`$0E0000`
- 執行時函式：`$0B7550`

## 建置

CI 使用 AR PL UMing（Arphic Public License）字型：

```bash
sudo apt-get install -y build-essential git python3-pil fonts-arphic-uming
make all
```

若本機字型路徑不同，可指定：

```bash
make all CJK_FONT=/path/to/uming.ttc
```

正式發行時需保留字型授權資訊。
