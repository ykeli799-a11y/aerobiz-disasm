# 反組譯查核筆記（現代版）

本文件只記錄已能從組譯指令直接確認的行為；尚未完整還原的計算不會先寫成遊戲規則。

## 玩家財務與季度

### CalcPlayerFinances ($0103B0)
- 玩家記錄基址：$FF0018 + player_index * $24。
- 費用累加：玩家記錄 +$0E 的 longword、$FF0290 + player*6 的三個 word、$FF03F0 + player*12 的三個 word、$FF09A2 + player*8 +4 的 word。
- 收入累加：玩家記錄 +$0A 的 longword、$FF09A2 + player*8 的 word。
- 最後輸出 income、expenses、income-expenses。
- 現代版 `calculate_player_finances` 已按上述欄位及 word/longword 寬度建模。

### InitQuarterStart ($027D66)
- 季度初始化補助、現金下限、累計值清除與 AI 暫存欄位重設已在狀態文件記錄。
- 此函式不等於季度結算；不能拿初始化程序代替結算程序。

## 玩家回合的角色選擇與成本

### ProcessPlayerTurnAction ($00D764)
- 一般槽位選擇後進入目的地／角色清單。
- 國內清單索引小於 $20 時，使用 $FF1704（每列 6 bytes）及 $FF0420 的資料。
- 國際／聯盟清單索引大於等於 $20 時，使用 $FF15A0（每列 4 bytes）及 $FF0460 的資料。
- 選擇項目的 ID 會送入 CalcCharValue；玩家現金足夠時才顯示確認購買。
- 確認後扣除成本、更新 $FF0338 的槽位資料，並在角色資料首 byte 設定玩家持有旗標。
- 這個流程是角色招募／配置，不是飛機採購。

### CalcCharValue ($00E08E)
- 由角色索引讀取 ROM 表 $5E31A 的描述資料。
- 透過 GetCharStat ($009D92) 讀取玩家／角色統計值。
- 透過 Multiply32、SignedDiv、UnsignedDivide 等共用數學程序計算成本，並使用 $FF0006 的遊戲計時值及目前遊戲階段。
- 公式涉及多個表與縮放參數；尚未完成每個參數的語意核對，因此現代版暫不模擬其數值。

### SelectRouteDestination ($00DA8C) / BrowseCharList ($008E0C)
- BrowseCharList 提供方向鍵移動、A 確認、B 取消、Start/C 開啟完整角色瀏覽器。
- 選擇結果會再檢查 $FF09D8 對應狀態的低兩個 bit；不符合條件會顯示不可用訊息並返回清單。
- 因此選單呈現、可選狀態與角色成本是三個不同層次，不能只做一個下拉選單就視為還原原版。

## 航線收入相關程序：不可混為一談

### CalcRouteRevenue ($011906)
- 讀取 $FF0338 中玩家的槽位資料。
- 一般槽位會呼叫 GetModeRowOffset 與 CalcCharRating，依評分、槽位成本與列偏移計算一個收入級距。
- 特殊槽位類型 6 直接讀取槽位 +3 byte；其他特殊類型回傳最低值 1。
- 回傳值再乘以 3。
- 這個函式在 FinalizeQuarterEnd 的談判流程中用來檢查收入級距，不等同於季度總收入結算。

### CalcRevenue ($0092BC)
- 依傳入模式走不同計算分支，讀取玩家路線資料、城市／角色資料與票價／需求相關資料。
- 包含多種縮放及除法步驟；尚未將各模式輸入與輸出完整對應到現代資料模型。
- 在完成參數與呼叫點追蹤前，不把此程序簡化成「班次 × 票價」公式。

## 下一步查核
1. 追蹤 CalcCharValue 所用 ROM 描述表 $5E31A 的資料來源與各欄位含義。
2. 追蹤 CalcRevenue 的所有呼叫點，區分各模式及累計結果寫入位置。
3. 追蹤 FinalizeRevenue／季度結算呼叫鏈，確認財務累計值何時寫入玩家記錄。
4. 再將已核實的規則加入 C++ 核心及測試。
