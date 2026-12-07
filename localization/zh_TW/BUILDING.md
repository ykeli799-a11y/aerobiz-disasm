# 建置繁體中文版 ROM

## 必要環境

- Python 3
- Pillow
- AR PL UMing CJK 字型
- GCC、Make、Git（用於建置 VASM）

Ubuntu / GitHub Actions：

```bash
sudo apt-get update
sudo apt-get install -y build-essential git python3-pil fonts-arphic-uming
make all
```

## 建置流程

`make all` 會依序：

1. 驗證翻譯文字及 printf 參數。
2. 產生 16×16、1bpp 字型；每個字形 32 bytes，依左上、右上、左下、右下四個 8×8 區塊排列。
3. 產生重新定位文字 blob 與舊字串位址指標表。
4. 建置 VASM 68000 組譯器。
5. 組譯 1 MiB ROM。
6. 更新 Mega Drive ROM header checksum 並執行 ROM 驗證。

預期輸出：`build/aerobiz.bin`

若本機字型路徑不同，可指定：

```bash
make all CJK_FONT=/path/to/uming.ttc
```

ROM 必須在模擬器中確認開機、選單、對話、城市名稱、航空公司名稱與季度報告等文字顯示正常，才算完成。單純產生翻譯 CSV 或字型資料不代表 ROM 已可玩。