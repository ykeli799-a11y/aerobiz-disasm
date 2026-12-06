# 繁體中文字型與字串格式

- ASCII 與 printf 格式參數維持原樣。
- 繁體中文字採用 Big5 雙位元組編碼。
- 68000 文字繪製器辨識 Big5 lead byte，透過 Big5 索引表取得 glyph ID。
- 每個中文字使用一個 8×8 Mega Drive 4bpp tile（32 bytes）；執行時以 64 格 VRAM 快取載入。
- Big5 索引表只涵蓋合法 Big5 lead/trail 範圍，避免建立 128 KiB 的完整 Unicode 查表。
- 翻譯字串另存於 ROM 空白區，原始程式指向舊字串的指標由 pointer map 轉址；不會覆寫原字串池。

## 建置

CI 使用 AR PL UMing（Arphic Public License）字型：

```bash
python3 -m pip install Pillow
python3 tools/build_zh_font.py --font /usr/share/fonts/truetype/arphic/uming.ttc
python3 tools/encode_zh_strings.py
python3 tools/build_translation_blob.py
```

字型檔授權資訊需隨正式發行版本一併保留。
