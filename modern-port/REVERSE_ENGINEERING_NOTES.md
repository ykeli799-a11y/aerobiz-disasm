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

## 航線營運與季度摘要：進一步查核

### CalcRevenue ($0092BC)
- 以玩家記錄 `$FF0018 + player * $24` 及航線／機隊資料區 `$FF9A20 + player * $320` 為輸入。
- 第一個參數選擇計算模式；目前能確認至少有 mode 0、mode 1 與其他模式三條不同分支，不能將三者合併成同一公式。
- mode 0/1 逐筆掃描每筆 20-byte 資料，略過狀態 byte +$0A 的 bit 1 已設定項目；再呼叫共用查表／評分與整數數學程序。
- 玩家記錄 +$04 與 +$05 兩個 byte 共同決定掃描筆數上限。
- mode 0 與 mode 1 的縮放常數不同；中途都把中間結果限制在 0–10，再套用不同倍率。
- 其他模式會掃描 89 個城市項目，依城市與玩家狀態累加，再以玩家資料表中的上限值截斷。
- 所有分支最後仍會套用傳入參數、全域遊戲計時值及固定縮放。現階段尚未完全解出每個表格欄位的遊戲語意，因此不將這段程式直接簡化成票價 × 班次。

### CalcRouteProfit ($012076)
- 依玩家索引讀取玩家記錄與 40 個 route slot（每筆 $14 bytes）。
- 會逐一檢查傳入的 32-bit 活躍機隊 bitmask；對啟用項目呼叫 `CalcRouteValue`，將 16-bit 回傳值累加至玩家記錄 +$06（現金欄位）。
- 接著掃描 40 個航線槽位，處理 status bit 7 標記的待更新／清除項目：調整兩端城市的容量／頻率資料、計算關係值補償、清除並壓縮槽位陣列。
- 清理後會重建玩家的機隊 bitmask 與航線可用性表。
- 這個函式會直接改變現金與航線網路狀態；它不是單純的利潤查詢函式。其名稱雖為 CalcRouteProfit，實際包含結算與網路重建副作用。

### CalcRouteValue ($012E2E)
- 依角色／城市索引呼叫 `GetCharStat` 取得統計值。
- 以該項目的 +$03 byte 建立中間基數：`((value * 16 - value) * 2) + 600`，再乘上 `(stat + 1))，最後做帶符號修正的除以 4。
- 因此可確認它不是單純以航線票價或班次計算；仍需確認 +$03 byte 在各種路線／角色資料中的真正語意，才能映射成具名欄位。

### ShowQuarterSummary ($012E92)
- 讀取目前玩家及畫面類型，先檢查是否有可顯示的路線，再計算可獲利項目數。
- 若有可獲利項目，建立清單並讓玩家選擇槽位；選擇後呼叫路線評估程序，取得操作結果。
- 操作結果再交給另一個程序套用；之後呼叫財務結果計算程序，回傳該項目的利潤／成本值。
- 若結果大於 0，顯示收益訊息並詢問是否購買；玩家確認後將該金額從玩家記錄 +$06（現金）扣除。
- 若不獲利或玩家拒絕，清空該筆畫面記錄並回到流程。
- 完成後載入結算畫面並顯示關係面板。
- 這證實「季度摘要中的路線項目購買」是獨立流程，不能和一般玩家回合的角色招募或飛機購買混在一起。

## 現代版實作原則
- 現金（玩家記錄 +$06）、收入累計（+$0A）及費用累計（+$0E）是不同欄位；不能把 route value 加到季度收入欄位。
- 對具有副作用的結算函式，必須在核心中拆成明確的狀態轉移，並以測試覆蓋；不可把它假裝成純計算函式。
- CalcRevenue 的完整數值公式仍未足夠可靠，暫不將其移植為最終航線營收公式。

## AnalyzeRouteProfit ($029580)：逐階段確認季度費用預估

這個程序是每幀執行的盈利分析／費用預估，不是季度收入結算。它會先清空兩組費用預估緩衝區，再依五個階段計算，最後直接從玩家現金扣除總額。

### 第 1 階段：89 個城市／統計項目
- 讀取 `$FF1298` 的 89 筆、每筆 4 bytes 的統計描述，以及 `$FF8824` 的啟用旗標。
- 對每個啟用項目、每個玩家，若 `$FFBA80` 對應城市人氣 byte 非零，呼叫 `GetCharStat(player, stat_type)`。
- 主要乘數為 `max(1, descriptor[+1] / 10) × city_popularity × (stat + 2)`。
- 再乘上時間倍率 `(frame_counter / 3 + 30)`，除以 100，結果最低為 1。
- 累加到 `$FF0290 + player*6 + 0`。

### 第 2 階段：每位玩家最多七個機隊槽
- 透過 `BitFieldSearch` 取得槽位對應統計項目，找不到（$FF）就跳過。
- 使用 `(descriptor[+3] + 20) × (stat + 1)`，再乘時間倍率 `(frame_counter / 3 + 30) / 100`。
- 累加到 `$FF0290 + player*6 + 2`。

### 第 3 階段：每位玩家四個 $FF0338 配置項
- 只處理 entry[+1] == 1 的有效項目。
- 計算 `descriptor[+1] × (stat + 1) / 4`，最低值為 1。
- 寫回 entry[+4]，並累加到 `$FF0290 + player*6 + 4`。

### 第 4 階段：三種機型類別
- 讀取 `$FF0120` 每位玩家的三個類別數量。
- 對類別 0、1、2 分別呼叫 `CalcRevenue(player, category, count)`。
- 結果寫入 `$FF03F0 + player*12` 的 +0、+2、+4 三個 word。

### 第 5 階段：扣除現金
- 將 `$FF0290` 每位玩家的三個 word 與 `$FF03F0` 每位玩家的三個 word 相加。
- 從玩家記錄 +$06（現金）直接扣除總額。
- 所以這六個 word 是每幀預估費用／成本項目；不能把它們誤認為玩家已實現的季度收入。

### 與 CalcPlayerFinances 的關係
- `CalcPlayerFinances ($0103B0)` 讀取這兩組緩衝區的六個 word，並與玩家記錄 +$0A（收入）及 +$0E（費用）等欄位合併，產生財務摘要。
- `AnalyzeRouteProfit` 會在分析過程中重算緩衝區並扣現金；`CalcPlayerFinances` 則讀取既有值計算摘要。兩者職責不同。
- 現代版目前只有財務摘要的讀取模型，尚未移植這五階段預估與每幀扣款；不可將摘要測試當成營運模擬已完成的證明。

## GetCharStat ($009D92)：統計值來源已確認
- 輸入為 player_index 與 stat_type。
- 先從 `$FF1298 + stat_type*4` 讀取描述表首 byte 作為 stat 欄位索引。
- 再讀取 `$FF05C4 + player_index*$39 + field_index`，回傳該 byte（0–255）。
- 因此 `GetCharStat` 不是直接以城市 ID 查詢，而是以 89 筆描述表將 stat_type 映射到玩家 0x39-byte 統計記錄中的欄位。

## CalcRevenue ($0092BC)：目前可確定的記憶體結構
- 第一個參數為玩家索引；第二個參數分支值為 0、1 或其他類別；第三個參數為該類別數量／倍率。
- 玩家記錄位址為 `$FF0018 + player*$24`，航線記錄位址為 `$FF9A20 + player*$320`，每筆航線記錄長度 $14 bytes，共 40 筆。
- mode 0/1 逐筆讀取 route +$0A 的狀態 bit 1，設置時略過；否則讀 route +0、+$01 送入城市／關係查詢，並以 route +$03 的 byte 參與乘數計算。
- mode 0 以 50 為縮放分母，mode 1 以 20 為縮放分母；兩者都將中間評分限制在 10，再套用不同固定係數。
- 其他模式逐一掃描 89 筆統計描述與城市人氣矩陣，再與機型類別描述中的上下限比較。
- 最後所有模式都再套用傳入的第三參數、固定縮放 50/100，以及 `(frame_counter/3 + 30)/100` 的時間倍率。
- 這已確認 CalcRevenue 的輸入與縮放骨架，但城市／關係查詢、route rating、機型類別描述表及整數除法呼叫的完整語意仍需逐一解碼。不能直接把上述倍率當成最終「航線票價公式」。

## 現代 Route 模型的待修正風險
- 原版航線記錄是每筆 $14 bytes、40 筆／玩家，起點、終點、機型、頻率及狀態等資料以 byte／packed 欄位保存。
- 目前 C++ `Route` 使用較方便的高階欄位（16-bit 城市 ID、16-bit 機型 ID、票價、收入等），並非原版 RAM record 的逐 byte 對應。
- 在完成每個 offset 的核對前，不應把 C++ `Route` 宣稱為可直接序列化回原版航線資料；後續需要分離 `RouteRecord`（原版相容資料）與遊戲邏輯用的高階 Route view。



## 航線記錄 +$03：語意暫不命名
- `GetRouteSlotDetails ($02037C)` 會讀取航線記錄 +$03，並用它作為隨機選取／數量上限的依據。
- `CalcRevenue ($0092BC)` 的 mode 0/1 計算也會讀取 route +$03，參與評分乘數。
- 因此目前只能確認它是重要的 byte 欄位，不能單憑其中一個呼叫點將它命名為「每週班次」或「航班頻率」。
- C++ 的 `OriginalRouteRecord` 已將存取名稱改為中性的 `parameter_03()`，避免錯誤語意滲入規則層。
- 原版每玩家 route array stride 為 $320；40 筆 × $14 bytes = $320，已加入編譯期檢查。
- 記錄中未確認的 bytes 保留原值；修改已確認欄位不會破壞未知資料。

## ShowQuarterSummary ($012E92)：季度摘要的實際流程
- 讀取目前玩家 `$FF0016` 與畫面／情境 ID `$FF9A1C`。
- 先檢查該玩家是否有可檢視的航線，再統計可獲利項目；若沒有，顯示對應的「無可獲利航線」摘要。
- 有可獲利項目時，建立清單並讓玩家選擇一個槽位；選擇取消會結束選擇流程。
- 對選定項目呼叫評估程序，將結果寫入 `$FF0338` 的 8-byte 顯示／談判記錄（每玩家以 0x20 bytes 為 stride，每槽位 8 bytes）。
- 後續 `$01377E` 回傳該項目的本季現金差額；只有結果為正且玩家確認，才將金額從玩家記錄 +$06（現金）扣除，並把該槽位標記為已確認。
- 這個程序不是一般季度營收結算，也不是把收入寫入玩家記錄 +$0A；它是季度摘要畫面中的項目檢視、評估與購買／確認流程。

## CalcPlayerFinances ($0103B0)：$FF09A2 區塊的每玩家布局
- `$FF09A2 + player*8` 是每位玩家 8 bytes 的區塊。
- 區塊 +0 word 加到玩家記錄 +$0A（收入）；區塊 +4 word 加到費用。
- 區塊 +2 word、+6 word 未被此程序讀取，不能單憑相鄰位置推斷其意義。
- 同一程序讀取 `$FF0290 + player*6` 的三個 word、`$FF03F0 + player*12` 的三個 word，以及玩家記錄 +$0E 的 longword，合併成費用總額。
- 這也表示 C++ FinanceInputs 雖然已有收入、費用兩個明確欄位，但目前沒有保留 $FF09A2 區塊中 +2、+6 的原始 word；後續應改成完整 8-byte raw block，避免遺失未知資料。

## AnalyzeRouteProfit ($029580)：六個現金扣款項目的來源
- 程序開頭會把 `$FF0290` 的 4 × 6 bytes 全部清零；每位玩家 6 bytes，內含三個 word。
- 第一組三個 word 分別由三種來源累加：
  1. `+$00`：89 個城市／stat 項目的城市資料與玩家 stat 預測值。
  2. `+$02`：每玩家最多 7 個 aircraft assignment slots 的 stat 貢獻。
  3. `+$04`：每玩家 4 個 `$FF0338` negotiation/route entries 的有效項目貢獻。
- 第二組 `$FF03F0 + player*12` 的前三個 word，分別由 `CalcRevenue(player, mode 0/1/2, class count)` 填入；其三個數值對應三種 aircraft sub-category。
- 最後把兩組合計六個 word 相加，直接從玩家記錄 +$06 現金扣除。
- 因此雖然反組譯註解沿用 expense_tab 名稱，六個欄位的來源並非單純「每月飛機維修費」；其中包含城市、飛機配置、談判槽位與 CalcRevenue 的預測計算。重製版不可把它簡化成固定飛機單價或每架飛機固定維護費。
- `ComputeMonthlyAircraftCosts ($00BC84)` 是另一條資料準備流程：它根據 hub city、區域 aircraft type ranges、quarter modifier 與隨機分配，更新 `$FFBA80` city_data 與 `$FF8824` 的預算／上限 byte。它本身沒有直接寫入 `$FF0290` 或 `$FF03F0`；後者由 `AnalyzeRouteProfit` 計算。
- `CalcPlayerFinances ($0103B0)` 只讀取上述兩組緩衝區當下已存在的六個 word，並與玩家記錄 +$0E、`$FF09A2` +0/+4 合併成財務摘要；它不負責產生這些預測值。

## UpdateRouteRevenue ($011F6E) 與 CalcRouteProfit ($012076) 的分工
- `UpdateRouteRevenue` 走訪每玩家 `$FF0338` 區塊中的 4 個 8-byte entries，只處理狀態 byte +1 等於 3 的項目；會檢查 aircraft availability mask，再呼叫 `CalcRouteValue`，把回傳值加到玩家記錄 +$06 現金。
- 它也會清理狀態為 6、但已不再符合可用條件的 placeholder entries。
- `CalcRouteProfit` 則處理另一個資料層：玩家 40 筆 × 20-byte 的 `$FF9A20` 航線記錄，以及 32-bit aircraft slot mask。它把有效 aircraft slot 的 `CalcRouteValue` 加到現金，並清除 pending-update bit 7 的失效航線、調整城市資料、補償關係值、壓縮航線陣列，最後重建 fleet／route availability。
- 兩者都可能直接改變現金或路線狀態，但不是季度財務摘要的收入／費用欄位本身；不可把它們當成純粹的 `revenue = ticket_price × flights` 計算器。



## `$FF0120` 飛機配置記錄：三個類別數量
- `AnalyzeRouteProfit ($029580)` 讀取 `$FF0120 + player*4` 的玩家記錄。
- +1、+2、+3 三個 byte 分別作為三個飛機子類別的數量，對應呼叫 `CalcRevenue(player, 0, count)`、`CalcRevenue(player, 1, count)`、`CalcRevenue(player, 2, count)`。
- +0 byte 在這條流程中未被讀取，現階段不替它命名。
- 現代版以 `OriginalAircraftAssignmentRecord` 保存完整 4-byte 記錄，只提供三個已確認 count accessor；不把這些數量直接當成飛機實體清單或機隊 bitmask。


## 現代核心：AnalyzeRouteProfit 六項扣款階段
- `ProfitabilityCostInputs` 對應程序產生的兩組三個 word：A 組 `$FF0290`、B 組 `$FF03F0`。
- `apply_profitability_costs(Player&, costs)` 將六項值寫入玩家 `FinanceInputs`，計算六項總和，並直接扣減 `Player::cash`。
- 這個操作不增加 `QuarterLedger::expenses`；`CalcPlayerFinances` 之後讀取緩衝區產生財務摘要，兩者職責分開。
- 此次只移植 `AnalyzeRouteProfit` 已確認的最後加總／扣款階段。五個階段中前三階段的資料掃描與第四階段 `CalcRevenue` 仍需完整還原，不能把測試用輸入當成已完成營運模擬。


## AnalyzeRouteProfit 第 3 階段：單筆配置項成本貢獻已移植

- 新增 `calculate_route_slot_cost_contribution(descriptor_quality, stat_value)`。
- 依原組譯：兩個 byte 值相乘，其中統計值先加 1，再除以 4；結果低於 1 時強制為 1。
- 此階段只處理 `$FF0338` 中 `entry[+1] == 1` 的項目，並把結果加到該 entry 的 +$04 word 及玩家 `$FF0290` 成本緩衝區 +$04。
- 本次只移植可獨立驗證的單筆數值公式；尚未把整個 4 玩家 × 4 項目掃描、統計資料讀取及緩衝區更新宣稱為完成。
- 測試涵蓋一般值、最低值、零品質及最大 byte 輸入。


## AnalyzeRouteProfit 第 1 階段：城市／統計預測公式已移植

- 新增 `calculate_city_stat_forecast`，對應 89 個 stat/city 項目中單一玩家的預測值計算。
- 活躍城市條件為 popularity byte 非零；零值直接回傳 0，對應原程式跳過該玩家城市項目。
- 品質因子為 descriptor[+$01] / 10，至少為 1；乘上城市 popularity 與 (GetCharStat + 2)，再右移 2 位。
- 時間倍率為 signed frame_counter / 3 + 30；乘上前述中間值後除以 100，預測值最低為 1。
- 本次移植的是單一項目的算式，尚未移植 89 項 × 4 玩家掃描、$FF8824 活躍旗標讀取及 $FF0290 累加器寫入。
- 測試涵蓋一般值、品質因子下限、非活躍城市與時間倍率增長。


## AnalyzeRouteProfit 第 2 階段：單一機隊欄位預測公式已移植

- 新增 `calculate_aircraft_slot_forecast`，對應每位玩家最多 7 個機隊欄位中的單筆有效項目。
- 原組譯讀取 stat descriptor[+$03]，加上 20，再乘以 (GetCharStat + 1)。
- 套用與第 1 階段相同的時間倍率：signed frame_counter / 3 + 30，最後除以 100。
- 本次只移植單筆公式；尚未移植 BitFieldSearch、七個欄位掃描及對 $FF0290[player]+$02 的累加。
- 測試涵蓋 descriptor 基礎值、額外縮放與時間倍率增長。


## 現代核心新增：前三階段盈利預測掃描

- 新增 `PlayerProfitabilityForecastInputs`，以單一玩家為範圍，保留原版掃描尺寸：89 個城市／stat 項目、7 個機隊槽、4 個配置項目。
- 新增 `calculate_player_profitability_forecast`，依原流程分別累加至 `$FF0290` 對應的三個 word：城市預測、機隊槽預測、配置項目貢獻。
- 城市階段會跳過未啟用描述項目及人氣為 0 的玩家／城市資料；機隊階段只計算 occupied slot；配置階段只計算 active entry，並把增量寫回該 entry 的 +$04 word。
- 累加及 entry +$04 更新採用 16-bit unsigned wrap，對應原組譯的 `add.w`。單筆公式仍由先前獨立測試的 helper 共用。
- 這次已將前三階段的資料掃描與累加串接起來；尚未從原始 RAM／資料表讀取輸入，也尚未接上 BitFieldSearch、GetCharStat、第四階段 CalcRevenue。因此它是可測試的核心計算層，不代表完整遊戲每幀流程已接通。


## 預測算式的 16-bit 中間值校正

- 再逐指令核對第 1、2 階段：兩者在時間倍率相乘前，都會先把 32-bit 中間結果移入 word register。
- 因此大輸入時必須先截取低 16 bits，再乘上時間倍率；不能只在最後回傳時才轉成 16-bit。
- 城市階段是乘積算術右移 2 位後截成 word；機隊階段是 `MULU.W` 後截成 word。
- C++ helper 已按此順序修正，並新增最大 byte 輸入測試，避免極端資料下與原版整數行為不一致。


## CalcRevenue 數學子程序追查補充

- 已核對 Multiply32 ($03E05C)：回傳 32-bit 乘積低 32 bits；不是任意精度乘法。
- SignedDiv ($03E08A)：有 16-bit divisor 快速路徑及完整 32-bit 慢速路徑，商採向零截斷。
- UnsignedDivide ($03E0C6)：處理 unsigned 32/32 除法，必要時使用 32-bit shift/subtract。
- CalcRevenue mode 0/1 都從玩家路線記錄逐筆讀取 +$0A 狀態旗標，略過 bit 1 已設定項目；以玩家記錄 +$04、+$05 的總和作為掃描上限。
- mode 0 使用表 $FFA6C1 的 12-byte 索引結果，mode 1 使用 $FFA6B9；兩者後續倍率分別涉及 $1388 與 $1D4C，並在後段套用傳入 count 及時間倍率。
- mode 2（及其他非 0/1 模式）會掃描 $FFBA81 相關城市旗標，再依玩家記錄 +$01 對應的描述項目做上限比較。
- 雖然乘除法原語已確認，但路線記錄查表程序 $006F42、$0074E0 及 mode 2 使用的表格語意尚未完全對上，故仍不能安全寫成正式 CalcRevenue 公式。下一步應先還原這些查表輸入／輸出，而不是猜一個商業收入模型。


## GetCharStat exact lookup ($009D92)

The original routine performs a two-stage byte lookup:

1. Read the stat type argument and multiply it by four.
2. Use that offset into descriptor table $FF1298; the descriptor's first byte is the character-field offset.
3. Read the player index, multiply by $39 (57 bytes), add the descriptor field offset, and read one byte from $FF05C4.
4. Return the byte as an unsigned value.

The modern core now exposes this as CharacterStatLookupData and get_character_stat. The data model keeps the 89 descriptor offsets separate from the four 0x39-byte player character records. Invalid player/stat indices and descriptor offsets outside the record return std::nullopt; these are defensive host-side bounds checks, not original-game branches. The disassembly does not justify assigning gameplay names to individual descriptor indices yet.


## CalcRevenue common final scaling ($009530-$00957A)

The three mode branches converge at $009530 after preparing a numerator in D0 and a mode-specific divisor in D1. The common tail is isolated as `finalize_calc_revenue`:

1. Unsigned-divide the D0 numerator by the D1 divisor prepared by the selected mode. Modes 0 and 1 supply 10000 after their own scaling; mode 2 supplies 50 with its capped city/stat accumulator.
2. Multiply by the third CalcRevenue argument (the caller-supplied flight/count
   factor), retaining the low 32 bits as `Multiply32` does, then unsigned
   divide by 100.
3. Sign-extend global frame counter `$FF0006`, signed-divide by 3 (truncate
   toward zero), add 30.
4. Multiply the prior result by that time ramp, retain the low 32 bits, and
   unsigned-divide by 100.

This models only the shared tail. The mode-specific numerator and divisor must be prepared before this function is called. The frame counter is represented as an explicit argument so
the core has no hidden emulated-RAM dependency.


## CalcRevenue mode 2 accumulator：城市旗標與描述表上限已移植

- 依 $009490-$00952C 的指令，mode 2 逐一掃描 89 個項目；每項旗標位於 $FFBA81 + stat_index*8 + 4，旗標非零才納入。
- 每個啟用項目累加其 $FF1298 描述的 +1 byte 與 +3 byte 乘積。
- 掃描完成後，以玩家記錄 +$01 作為描述索引，取該描述 +1 與 +3 byte 的乘積作為上限；累加值大於上限時回傳上限，否則回傳累加值。
- 現代核心新增 CalcRevenueMode2Inputs 與 calculate_calc_revenue_mode2_accumulator，並對索引越界回傳 std::nullopt。這裡只實作 mode 2 匯入共用縮放前的 accumulator；仍需把真實 RAM／描述表接入，mode 0/1 的 $006F42 與 $0074E0 路線查表也尚未完成。
- 測試覆蓋城市啟用旗標、累加、描述上限截斷及無效玩家描述索引。


## CalcRevenue ($0092BC)：mode 2 的逐指令查核

- mode 0 與 mode 1 分別在 $0092BC 的分支 $009302、$0093D4 掃描航線記錄；任何非 0、非 1 的 mode 都進入 $009490 的城市／統計分支。
- mode 2 的城市旗標位址計算為 `$FFBA81 + stat_index*8 + player_index*2`。每個 stat 項目只檢查該玩家對應的旗標 byte；旗標為 0 就跳過。
- 啟用項目讀取統計描述表 `$FF1298 + stat_index*4` 的 +1 與 +3 byte，呼叫 `Multiply32` 相乘後加到 32-bit 累加器。
- 玩家記錄 `$FF0018 + player_index*$24` 的 +1 byte 是描述索引。該索引乘 4 後，從統計描述表讀取 +1 與 +3 byte，再相乘形成上限；城市累加值與上限比較，取較小者。
- mode 2 後續共用 CalcRevenue 尾段：先除以 50，再乘第三參數並除以 100；再乘 `signed(frame_counter)/3 + 30`，最後除以 100。除法呼叫使用原版整數除法程序，非浮點運算。
- 現代版 `CalcRevenueMode2Inputs` 的 `city_flags[stat_index]` 應理解為「已按指定 player_index 抽取的 89 個旗標」，不是完整的 89×4 矩陣；描述索引也必須來自該玩家記錄 +1 byte。
- mode 0/1 中的 `$006F42`（路線端點／關係查詢）與 `$0074E0`（路線記錄評分）目前尚未取得足以驗證的程序內容。即使兩模式的掃描界限、略過旗標、表格基址、倍率常數及共用尾段已確認，也不能在這兩個 helper 解碼前聲稱 mode 0/1 已完整移植。
- mode 0 使用表 `$FFA6C1`、除數 50、中間上限 10、固定係數 5000；mode 1 使用表 `$FFA6B9`、除數 20、中間上限 10、固定係數 7500。兩者 route +3 byte 都參與兩次整數乘法；其真正遊戲語意仍未確定。


## CalcRevenue mode 0/1：兩個共用 helper 已解碼

### CharCodeCompare ($006F42)
- 輸入為兩個 route endpoint byte（CalcRevenue 依序傳入 route +0 與 route +1），回傳 16-bit 相容／評分索引；函式先排序兩個代碼，因此端點順序不影響比較。
- 兩個代碼相同時回傳 0。
- 若兩者都小於 32，呼叫 `CharPairIndex(limit=32, min_code, max_code)`，以 ROM 表 `$5E356` 取出一個 byte 分數。
- 若任一代碼大於等於 32，兩者都必須小於 89；再以 `RangeLookup` 比較兩者分類。分類不同、代碼超出範圍，或排序後較小代碼仍大於等於 32，回傳 `$FFFF`。
- 跨低／高代碼的有效配對，依分類 0–6 選擇 ROM 表 `$5E546`、`$5E5BE`、`$5E5C8`、`$5E5D8`、`$5E61E`、`$5E630`、`$5E670`，以 `$5ECBC + category*4` 的兩個基準 byte 計算表索引。
- 成功分數最後經遮罩與整數縮放，失敗 `$FFFF` 則直接保留。完整重現仍需把上述 ROM 查表資料納入資料層；不能只用城市距離或相同區域代替。

### GetByteField4 ($0074E0)
- 輸入為 route record pointer，回傳 `route[2] >> 4 & 0x0F`。
- 因此 CalcRevenue mode 0/1 以 route +2 的高 nibble 作為 0–15 的分類索引，再乘 12 查詢 `$FFA6C1`（mode 0）或 `$FFA6B9`（mode 1）。
- route +2 低 nibble 在這個 helper 中不參與計算；不能將整個 byte 當作單一 aircraft ID。

### CalcRevenue mode 0/1 目前已確定的中間資料流
- 每筆有效 route：先用 route +0/+1 呼叫 `CharCodeCompare`；再以 route +2 高 nibble查表取得該類別的 byte 權重；route +3 參與後續乘法。
- mode 0 將累加值除以 50，截到最高 10，再套用 5000/10000 的倍率路徑；mode 1 將累加值除以 20，截到最高 10，再套用 7500/10000 的倍率路徑。這裡記錄的是組譯常數與整數步驟，尚不把它們命名成票價、班次或機型維護成本。
- `CharCodeCompare` 及 `GetByteField4` 的函式本體已存在反組譯專案；尚缺的是完整 ROM 查表資料與 mode 0/1 對應的單元測試資料，故此刻仍不能宣稱 mode 0/1 C++ 移植完成。


## CalcRevenue mode 0/1：乘除順序逐指令確認（修訂）

以下是可直接由 `CalcRevenue.asm` 與 math helper 的指令確認的資料流；不對 route +3 的遊戲語意作猜測：

1. 對未設 route status bit 1 的記錄，呼叫 `CharCodeCompare(route[0], route[1])`，結果暫存於 D2。
2. 呼叫 `GetByteField4(route)`，得到 `(route[2] >> 4) & 0x0F`；乘 12 後作為 `$FFA6C1`（mode 0）或 `$FFA6B9`（mode 1）的 byte 查表索引。
3. 以 D2 除以十進位 800（`SignedDiv`），再加 4；結果乘 route[3]，再乘上述查表 byte，累加到 32-bit D4。此順序是「除 800、加 4、乘 route[3]、乘表權重」，不能改寫成先乘後除。
4. mode 0：D4 以 `SignedDiv` 除以 50；結果上限 10；乘 5000，再乘 3，最後以 `UnsignedDivide` 除以 10000。
5. mode 1：D4 以 `UnsignedDivide` 除以 20；結果上限 10；乘 7500，再乘 3，最後以 `UnsignedDivide` 除以 10000。
6. 兩模式接入共同尾段：除以 50，乘第三參數，除以 100；再乘 `signed(frame_counter)/3 + 30`，最後除以 100。

`Multiply32 ($03E05C)` 是低 32-bit unsigned 乘法；`SignedDiv ($03E08A)` 是 signed 32/32 除法；`UnsignedDivide ($03E0C6)` 是 unsigned 32/32 除法。這些 helper 的實作也已存在 `disasm/modules/68k/math/`。C++ 移植必須保留每個中間步驟的 32-bit 截斷與 signedness，否則結果可能與 68000 不同。


## 現代核心已移植的 CalcRevenue 前置 primitive

- `calculate_char_pair_index(code_a, code_b, limit)` 已依 `CharPairIndex ($0071DE)` 實作：拒絕超出 limit 或相同代碼，排序後回傳 `upper*(upper-1)/2 + lower`。這是 CharCodeCompare 低代碼分支的 ROM 表索引，不是完整相容分數。
- `get_route_revenue_class_index(packed_route_byte)` 已依 `GetByteField4 ($0074E0)` 實作，回傳 route +$02 高 nibble。
- 兩項 primitive 均有 CTest 覆蓋，包括反向輸入對稱性、相同代碼／越界拒絕，以及 nibble 抽取。
- `CharCodeCompare` 本身仍需要把 `$5E356`、`$5ECBC` 與 `$5E546-$5E67F` ROM 表，以及 `RangeLookup` 的分類結果完整納入核心資料；目前不以 placeholder 分數代替。


## RangeLookup ($00D648) and CharCodeCompare ($006F42): C++ port

The C++ implementation in src/char_code_compare.cpp now follows the original branch structure.

### RangeLookup

- Uses the seven 4-byte entries at $05ECBC.
- For values below 32, compares against entry[0] + entry[1].
- For values 32 through 88, compares against entry[2] + entry[3].
- Returns category 0–6 at the first threshold strictly greater than the input.
- Returns 7 for value 89 and $FF for values 90 and above.

### CharCodeCompare

- Sorts the two byte codes, returning 0 immediately when they are equal.
- If both are below 32, calculates the triangular pair index and reads one byte from the 496-byte table at $05E356.
- Otherwise, both codes must be below 89; the lower code must be below 32; and both must resolve to the same category through RangeLookup.
- Subtracts the category's low/high range bases from the two codes, then applies the exact per-category mask and table selected by the original jump table:
  - category 0: mask $11, table $05E546
  - category 1: mask $05, table $05E5BE
  - category 2: mask $05, table $05E5C8
  - category 3: mask $0A, table $05E5D8
  - category 4: mask $06, table $05E61E
  - category 5: mask $09, table $05E630
  - category 6: mask $05, table $05E670
- Applies the original final mask/shift/multiply/divide/mask sequence to the table byte. It does not reinterpret the returned value as a newly designed percentage.
- Returns $FFFF for original failure branches. A host-side table-index guard also returns $FFFF rather than reading outside the C++ array; valid table inputs follow the ROM lookup path.

### Data source and verification boundary

The numeric arrays are extracted byte-for-byte from disasm/sections/section_050000.asm, with addresses retained in the implementation comments and source history. No ROM graphics or localized text are copied into the modern port. Unit tests cover boundary categories and representative lookup results. The implementation is source-disassembly-backed; comparison against the user's verified Traditional Chinese ROM remains a separate validation step.


## CalcRevenue modes 0/1 C++ port and shared-tail correction

The mode 0/1 calculation is implemented in src/calc_revenue_mode01.cpp. It consumes 40 byte-exact route records, the two route-slot count bytes from player record +$04/+ $05, the 16 × 12-byte runtime lookup block based at $FFA6B9, the low word of the third argument, and the signed global frame counter.

The runtime lookup block is one shared structure, not two independent tables: mode 1 indexes byte +1 of each 12-byte record (base $FFA6B9); mode 0 indexes byte +9 (base $FFA6C1). The class index is the high nibble of route byte +$02, multiplied by 12.

The port preserves the exact integer operation order and 32-bit wrap points from CalcRevenue. It also corrects the earlier common-tail abstraction: at $009530 D1 is mode-dependent. Modes 0/1 set D1=$2710 (10000) after their mode scaling; mode 2 sets D1=$32 (50). The generic finalize_calc_revenue now receives that divisor explicitly.

The current tests use controlled runtime lookup bytes to verify both modes, suspension filtering, and the 40-slot boundary. The producer/initializer of the full $FFA6B9 runtime block is still under investigation; until that is traced and connected, the two mode calculations are not a claim that the complete operating cycle has been ported.


### Runtime lookup producer: SortAircraftByMetric ($00C540)

- The actual 16 × 12-byte runtime block begins at $FFA6B8 and spans $C0 bytes.
- SortAircraftByMetric first fills that block with $FF, then selects a region-specific 16-entry source window from AircraftStatsByRegion at $05EDD0, using the region-to-start-index byte table at $05ECF8 and the scenario region byte at $FF0002.
- It performs a 16-pass selection sort. Candidate records are compared by byte +0 (ascending); ties compare byte +6 (ascending). Each selected 12-byte source record is copied into the next runtime record, and its source index is written to $FF1278.
- This confirms the CalcRevenue offsets: mode 1 reads record byte +1 ($FFA6B9), mode 0 reads record byte +9 ($FFA6C1), and ComputeDividends reads the word at record +2 ($FFA6BA).
- The modern CalcRevenue mode 0/1 function now reads +1/+9 from the 12-byte record model. The exact SortAircraftByMetric producer has not yet been ported, so callers/tests must supply records until that routine is migrated.


## SortAircraftByMetric ($00C540): C++ port

- The four-byte RegionAircraftIndex table at $05ECF8 is copied as {0, 12, 26, 37}; it selects a 16-record window in the 53-record, 12-byte AircraftStatsByRegion table at $05EDD0.
- The routine fills the $FFA6B8 192-byte runtime block with $FF, then performs 16 selection passes over the selected window.
- The exact comparison is lexicographic ascending: candidate byte +0 must be lower than the current best; if equal, candidate byte +6 must be lower. Equal values preserve the earlier source entry.
- Each selected 12-byte record is copied to the next runtime slot; the source record index is written to the corresponding $FF1278 byte.
- The C++ function sort_aircraft_by_metric reproduces this selection and returns both the 16 runtime records and their source indices. Tests assert the complete expected order for all four scenario regions.
- The CalcRevenue lookup byte offsets are now fully traced through the producer: mode 1 reads runtime record +1 ($FFA6B9), mode 0 reads +9 ($FFA6C1), and ComputeDividends reads the word at +2 ($FFA6BA).
