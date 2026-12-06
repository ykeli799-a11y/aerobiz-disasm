# 字型與字串編碼規格（工作草案）

- 原始 ASCII 與格式參數保持原樣。
- 繁體中文字使用擴充 token：`1B 43 glyph_hi glyph_lo`。
- 字型工具以 16×16 CJK 字型為輸入，縮成單一 8×8 tile，輸出 Mega Drive 4bpp tile bytes（每 tile 32 bytes）。
- glyph index 由翻譯 CSV 中實際使用的中文字排序產生；編碼工具會檢查缺字及 printf 格式參數是否被誤改。
- `1B 43` 是新擴充指令，現有 ROM 尚未支援。完成 RenderTextBlock、CountFormatChars、SkipControlChars 的 68000 改造並驗證後，才能把編碼字串寫回 ROM。
- 不會直接把 UTF-8 位元組放進遊戲字串池。

## 工具

```bash
python3 -m pip install Pillow
python3 tools/build_zh_font.py --font /path/to/traditional-chinese-font.ttc
python3 tools/encode_zh_strings.py
```

字型來源及授權必須隨正式發行版本一併記錄。
