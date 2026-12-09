# 現代版重建狀態

## 已建立
- 與原始 ROM 組譯工程分離的 C++20 專案。
- 玩家、城市、飛機、航線與季度財務資料模型。
- 航線新增、暫停、恢復、刪除。
- 飛機購買與資金不足檢查。
- 玩家財務計算已依 CalcPlayerFinances 的實際讀取位置拆分輸入。
- 季度開始資金補助、最低現金額、累計欄位重設及滿意度重設。
- 保留季度初始化時不會清除的 AI 參數欄位。
- 月份與季度日曆推進。
- 原版玩家回合的航線槽位選擇結果分流：0–3、4 以上、0xFF 取消／結束標記。
- GitHub Actions 自動編譯與測試。

## 已查核的原版行為
- 參考反組譯函式 `InitQuarterStart ($027D66)`：第一季度且玩家記錄旗標符合條件時增加 200,000，其他情況增加 100,000。
- 季度開始後現金最低維持 100,000。
- 當季與前季三組累計值均清零，滿意度設為 100。
- 部分 AI 決策參數保留，三個暫存參數清零。
- 上述位址與常數目前來自儲存庫的原版反組譯；由於使用者的繁體中文 ROM 雜湊不同，仍須逐項對照該 ROM，不能宣稱已完成 ROM 位址驗證。

## 財務公式：已按組譯讀取位置修正
`CalcPlayerFinances ($0103B0)` 的實際運算：
- 收入 = 玩家記錄 +$0A 的 longword + $FF09A2 區塊的 word。
- 費用 = 玩家記錄 +$0E 的 longword + $FF0290 區塊三個 word + $FF03F0 區塊三個 word + `$FF09A2 + player*8 +4` 的 word。
- 盈餘 = 收入 - 費用。
- 現代版資料欄位現在以 RAM 位置命名，不再把這些輸入臆測成「航線收入／航線費用」。
- 測試已改為覆蓋上述各項輸入的合計。

## 回合流程查核
- `RunPlayerTurn ($00D6BE)` 呼叫 `ManageRouteSlots ($0112EE)` 顯示玩家槽位選擇。
- 回傳 0–3 代表四個一般槽位，4 代表額外槽位區，0xFF 代表取消／離開。
- 0–3 會進入 `ProcessPlayerTurnAction ($00D764)`；4 以上交給另一個處理函式 $00E8AA；0xFF 結束玩家這輪的槽位操作。
- `ProcessPlayerTurnAction` 會進入目的地／角色清單選擇，按所選角色資料計算成本、檢查現金、詢問是否購買；確認後扣款並將角色標記為該玩家所有。這段不是「購買飛機」流程，不能混為一談。
- `SelectRouteDestination` 呼叫 `BrowseCharList`，並依 $FF09D8 的狀態位元檢查選擇是否可用。
- `CalcCharValue` 會讀取角色資料及遊戲階段，並呼叫數個共用數值函式；公式尚未完整解碼，因此暫不寫入現代版。
- 離開槽位操作後，依序呼叫 `FinalizeRevenue ($006A2E)` 與 $006B78。
- 額外槽位處理函式 $00E8AA 的具體語意仍待解碼。

## 尚未完成
- 對照繁體中文 ROM 驗證完整城市、機型、情境資料。
- 角色價值公式與選擇條件。
- 航線收入、費用、需求與飛機營運公式。
- 完整玩家輪替、AI 航空公司決策與事件系統。
- 原版選單、地圖、報表和畫面重建。
- SDL2 圖形介面。
- Android APK。

目前成果是可編譯、可測試的核心程式，不是可玩的遊戲。未經驗證的營運公式不會自行編造。

## 新增查核：航線收益與季度摘要
- `CalcRevenue ($0092BC)` 有多個模式分支，使用機隊／航線資料、玩家記錄中的掃描上限、城市狀態與遊戲計時值；目前不把它簡化為票價乘班次。
- `CalcRouteProfit ($012076)` 不只是查詢利潤：會把 `CalcRouteValue` 的結果加到玩家現金，清理待更新航線槽位，調整城市資料，並重建機隊與航線可用性表。
- `CalcRouteValue ($012E2E)` 以統計值及資料項目 +3 byte 進行整數運算；該 byte 的語意尚待查表，未寫成最終公式。
- `ShowQuarterSummary ($012E92)` 是另一套季度摘要操作：玩家選擇項目、檢查結果、確認後扣除現金。它與一般回合角色招募、飛機購買是不同流程。
- 現金（玩家記錄 +$06）、季度收入（+$0A）與季度費用（+$0E）明確分開。

本輪仍以反組譯查核與資料模型校正為主，尚未宣稱營運公式已完整移植。

## 本輪新增：每幀盈利分析流程
- 已完整拆讀 `AnalyzeRouteProfit ($029580)` 的五個階段：89 個城市／統計項目預估、七個機隊槽預估、四個配置項目預估、三類機型的 `CalcRevenue` 呼叫，以及六個 word 合計後從玩家現金扣除。
- `$FF0290` 每玩家 6 bytes，分別累加三種預估項目；`$FF03F0` 每玩家 12 bytes，前三個 word 儲存三類機型計算結果。
- `AnalyzeRouteProfit` 會直接扣現金；`CalcPlayerFinances` 讀取上述預估值來產生財務摘要。兩者不能當成同一個程序。
- 詳細算式、表格位置及尚未移植的部分已寫入 `REVERSE_ENGINEERING_NOTES.md`。
- 尚未把這套五階段邏輯加入 C++，因為仍需把 89 筆統計描述、城市人氣、玩家統計及機型類別資料映射到已驗證的資料表；直接寫入會是假資料。

## 新增查核：角色統計資料與營收輸入
- `GetCharStat ($009D92)` 已確認：`$FF1298 + stat_type*4` 的描述表首 byte 指定欄位，再從 `$FF05C4 + player*0x39 + field_index` 讀取統計 byte。
- `CalcRevenue ($0092BC)` 的三個參數及 mode 0／1／其他分支、航線記錄基址、每筆 20-byte 記錄、狀態 bit 與時間倍率已補充到查核筆記。
- 原版 route 是 40 筆、每筆 $14 bytes；目前 C++ Route 是高階邏輯模型，並非原版記憶體布局。後續需要另建原版相容 RouteRecord，再轉成邏輯 view。

## C++ 核心新增：原版航線記錄相容殼
- 新增 `OriginalRouteRecord`，固定 0x14 bytes，對應原版每位玩家 40 筆航線記錄。
- 目前只公開已由組譯碼確認的欄位：起點索引 +0、目的地索引 +1、packed 機型欄位 +2、尚未確認語意的 byte +3、狀態 byte +$0A。
- 增加暫停 bit 與 pending-update bit 的讀取方法，並加入 byte offset 單元測試。
- 原本的高階 `Route` 尚未移除；兩者目前分開，避免把未核對欄位硬塞入原版記錄。下一步要逐欄確認其餘 offsets，再建立 raw record 到邏輯 Route 的轉換。



## 航線 byte +$03 查核修正
- 不再把 +$03 直接稱為頻率：`GetRouteSlotDetails` 將它用作數量／隨機選取上限，`CalcRevenue` 也將它用於計算。
- C++ 已改用中性名稱 `parameter_03()`，並補上原版每玩家 $320 bytes、40 × $14 bytes 的編譯期檢查。
- 測試確認修改已知欄位時，未解析的其他 bytes 仍完整保留；狀態旗標修改也不會誤清除其他旗標。

## 財務資料區塊保留修正
- 查明 `$FF09A2 + player*8` 是每玩家完整 8 bytes；財務摘要只讀 +0 word 作收入、+4 word 作費用。
- +2、+6 word 尚未由這個函式確認用途，因此 C++ 已改為保存完整四個 word，不再只保留兩個已知值。
- 財務計算仍只使用已確認的 +0 與 +4；季度初始化會清空整個 8-byte 區塊。
- 已補上測試，確認未解讀的 +2、+6 word 可保留，且初始化時會清零。
- `ShowQuarterSummary` 的流程也已查明：它是季度摘要中的航線項目檢視與確認購買流程，不等同季度收入結算。

## 本輪營運計算查核
- 已釐清 `AnalyzeRouteProfit` 的六個扣款來源：城市／stat 預測、最多 7 個 aircraft assignment slots、4 個談判／route entries，以及 `CalcRevenue` 的三種 aircraft 子類別計算。
- `AnalyzeRouteProfit` 最後會把六個 word 合計，直接從玩家現金扣除；不能把這些值誤認成單純固定維修費。
- `ComputeMonthlyAircraftCosts` 主要更新城市資料與 aircraft 類別預算表，不直接寫入財務緩衝區；`AnalyzeRouteProfit` 才負責生成並扣除這些六項預測值。
- `UpdateRouteRevenue` 與 `CalcRouteProfit` 會直接改變現金及路線資料，屬於營運流程；它們不是季度財務摘要欄位的直接計算器。
- 本輪只提交已確認的反組譯流程與資料關係，尚未將不完整公式硬寫進 C++。



## InitQuarterStart 初始化範圍校正
- 再次逐指令核對 `$027D66`：它清除玩家記錄 +$0A 至 +$1E 的六個 longword 累計欄位，並重設批准度；沒有清除獨立的「上一季度」快照。
- C++ `initialize_quarter` 已移除對 `previous_quarter` 的清零，並新增測試確認上一季度報表資料保留。
- `CalcCharValue ($00E08E)` 已確認使用 `$5E31A + character_index*4` 的首 byte 作 500 的縮放輸入，並從 `$FF1298 + stat_type*4 +3` 讀取另一個 stat scaling byte；其完整業務語意仍未完全解碼。
- `ComputeQuarterResults ($018C80)` 只呼叫 `CountCharPerformance` 並格式化顯示季度角色表現摘要，不是財務結算程序。


## 航線機型欄位 +$02：packed nibbles
- 再核對 `CalcRouteProfit ($012076)` 清除失效航線時的事件統計更新：它將航線 +$02 的高 nibble 與低 nibble 分開取出，分別作為兩個機型類別索引。
- `OriginalRouteRecord` 新增 `aircraft_class_a()`（低 4 bits）與 `aircraft_class_b()`（高 4 bits）唯讀存取器；原始 byte 仍完整保留，不會拆開後重寫而遺失未知 bit。
- 新增測試：原始 byte `0x43` 應解讀為 class A = 3、class B = 4。
- `$FF09A2` 每玩家 8-byte 區塊已按原版初始化程序整塊清除；財務摘要只讀 +0 與 +4 兩個 word，+2、+6 保留為未知用途，不推測其語意。


## 新增：原版飛機類別數量欄位
- `$FF0120 + player*4` 是每位玩家 4 bytes 的飛機配置資料。
- `AnalyzeRouteProfit ($029580)` 讀取 +1、+2、+3 三個 byte，分別作為三種飛機子類別的數量，並以 mode 0、1、2 呼叫 `CalcRevenue`。
- C++ 新增 `OriginalAircraftAssignmentRecord`，保留完整 4 bytes，只公開已確認的三個數量欄位；+0 仍維持未解讀狀態。
- 已加入單元測試，確認三個類別數量讀取正確，且未知的 +0 byte 不受影響。


## 新增：每幀六項盈利分析成本的狀態轉移
- 新增 `ProfitabilityCostInputs`，明確保存 `AnalyzeRouteProfit ($029580)` 產生的兩組三個 word。
- 新增 `apply_profitability_costs`：將六個值寫入 `$FF0290`／`$FF03F0` 對應的玩家緩衝區，合計後直接從現金扣除。
- 此函式只移植已確認的「六項加總並扣現金」階段；89 城市統計、最多七個飛機槽、四個配置槽及 `CalcRevenue` 的數值產生公式仍未完整移植，不會以猜測數字代替。
- 新增測試：六項各為 1 至 6 時，合計扣款 21；現金由 1000 變 979，且不寫入季度費用帳。


## 現代核心新增：前三階段盈利預測已串接

- 已新增單一玩家的預測輸入模型：89 個城市／stat 項目、7 個機隊槽、4 個配置項目。
- 已實作前三階段的完整掃描／累加骨架：城市預測累加到第一個 word、有效機隊槽累加到第二個 word、有效配置項目累加到第三個 word。
- 第三階段會同步增加對應配置項目的 +$04 累計值；所有 word 累加遵守原版 16-bit 寬度。
- 單筆公式、inactive／empty 項目略過、四個配置項目的回寫均有單元測試。
- 尚未連接原版 RAM 資料載入、BitFieldSearch、GetCharStat 與第四階段 CalcRevenue；目前不是完整營運模擬，也不是可玩的遊戲。


## 最新查核補充

- 已確認原版 32-bit 乘法會保留低 32 bits，帶符號除法向零截斷；現代核心預測掃描另已補上 16-bit 中間值與累加回繞測試。
- CalcRevenue 的 mode 0/1 路線查表、mode 2 城市資料分支及共用尾段已分開追查；mode 0/1 的 runtime lookup table 來源仍需追蹤，因此尚未宣稱整個 CalcRevenue 完成。
- 目前前三階段有可執行的聚合函式及測試；第四階段 CalcRevenue 與完整 RAM 載入仍是阻塞項。


## 最新核心增補：角色能力查表與 CalcRevenue 共用尾段

- C++ 新增 `get_character_stat`，依原版 `GetCharStat ($009D92)` 的兩段查表方式，從 89 個 stat descriptor 的首 byte 取得角色資料欄位，再讀取指定玩家的 0x39-byte 角色記錄。
- 新增 `finalize_calc_revenue`，移植 `CalcRevenue ($0092BC)` 三個模式分支匯合後的共用尾段：累計值除以 50、乘呼叫端傳入的班次／數量因子並除以 100，再套用 `$FF0006 / 3 + 30` 的時間倍率並除以 100。
- 這個函式只接收 mode branch 已算出的累計值，不代表 mode 0／1 航線查表及 mode 2 城市掃描已完成；兩個子程序 `$006F42`、`$0074E0` 和 mode 2 資料語意仍需查明。
- 新增對應邊界與整數截斷測試。GitHub Actions 正在驗證最新提交；以 Actions 最終結果為準。


## 本輪新增：CharCodeCompare 相容度查表已移植

- 已將 RangeLookup ($00D648) 依原版 $05ECBC 七組 4-byte 範圍資料移植，涵蓋低代碼 0–31、高代碼 32–88、特殊代碼 89，以及 90 以上無效標記。
- 已將 CharCodeCompare ($006F42) 移植到 modern-port/src/char_code_compare.cpp。
- 直接從 section_050000.asm 取出原版數值表：$05E356 496 bytes、七組相容度表 $05E546 至 $05E67F，以及 $05ECBC 的七組分類範圍。
- 保留原版分支：相同代碼回傳 0；兩個低代碼走 triangular pair index；低／高代碼必須落在同一分類才進入分類表；兩個高代碼、跨分類及超界代碼回傳 $FFFF。
- 保留原版最後的位元遮罩與整數縮放步驟，沒有自行把相容度改成百分比或新增規則。
- 新增測試涵蓋範圍邊界、同代碼、低代碼配對、跨分類配對、反向參數、無效代碼。
- 目前驗證依據是 GitHub 反組譯中的 ROM 數值資料與指令；尚未逐項與使用者提供的繁體中文 ROM 執行結果做差異比對。


## 本輪新增：CalcRevenue mode 0／1 路線計算已接入

- 新增 CalcRevenueMode01Inputs，以原版 40 筆、每筆 $14 bytes 的 OriginalRouteRecord 為輸入，掃描上限由玩家記錄 +$04 與 +$05 兩個 byte 相加取得。
- 逐筆保留原版狀態 bit 1 跳過條件，並呼叫已移植的 CharCodeCompare 與 GetByteField4。
- 確認 $FFA6B9 是 16 筆、每筆 12 bytes 的 runtime lookup 區塊：mode 1 讀每筆 +1（$FFA6B9），mode 0 讀每筆 +9（$FFA6C1）。沒有把兩個位址誤當成互不相關的資料表。
- mode 0 保留 route compatibility / 800、加 4、乘 route +$03、乘 lookup byte、累加、/50、上限 10、乘 5000、乘 3、/10000 的原始順序。
- mode 1 保留 route compatibility / 800、加 4、乘 route +$03、乘 lookup byte、乘 10 後邏輯右移 5、累加、/20、上限 10、乘 7500、乘 3、/10000 的原始順序。
- 修正先前 common-tail helper 的錯誤假設：$009530 使用當時 D1 的除數，不是固定除以 50。mode 0/1 傳入 10000，mode 2 傳入 50。已更新 helper 簽名與測試。
- 新增 mode 0/1 測試，涵蓋 lookup 欄位差異、暫停航線略過及超出 40 筆範圍的 host-side 防護。
- 目前 route mode 的輸入資料已可注入測試，但 $FFA6B9 runtime 區塊的完整產生流程仍待追蹤；因此這是已移植計算流程，不代表完整營運週期已接通。


## CalcRevenue lookup 記錄位移再校正

- 追查 SortAircraftByMetric ($00C540) 後確認 runtime 記錄區基址是 $FFA6B8，每筆 12 bytes，共 16 筆。
- CalcRevenue mode 1 的 $FFA6B9 是每筆記錄 +1；mode 0 的 $FFA6C1 是每筆記錄 +9。ComputeDividends 的 $FFA6BA 則讀取同一筆記錄 +2 的 word。
- 已修正 CalcRevenueMode01Inputs、實作及測試欄位位移。前一版文件將兩個位移各少算 1 byte，已更正；目前不再沿用 +0／+8 的描述。
- SortAircraftByMetric 會先把 $FFA6B8 的 192 bytes 填成 $FF，再從 $05EDD0 的區域飛機資料排序複製 16 筆 12-byte 記錄；此產生流程尚未移植，仍是接通 CalcRevenue mode 0/1 的下一個依賴。


## 本輪新增：SortAircraftByMetric 已移植

- 已將 $05EDD0 的 53 筆、每筆 12 bytes 飛機區域屬性資料，以及 $05ECF8 的四個區域起始索引納入 C++ 資料層。
- 新增 sort_aircraft_by_metric，依情境區域選取 16 筆來源資料，重現原版 16 輪 selection sort，輸出排序後的 16 筆 runtime records（對應 $FFA6B8）及原始索引（對應 $FF1278）。
- 比較規則依指令確認為 byte +0 由小到大；若相同，再比較 byte +6 由小到大；相同時保留較早的來源項目。先前筆記將第二排序鍵寫成降冪，已修正為升冪。
- 四個區域的完整 16 項排序索引均已加入測試，並確認首筆記錄的 +1／+9 欄位可供 CalcRevenue mode 1／mode 0 使用。
- 現在 CalcRevenue mode 0/1 所需的 runtime lookup 資料已有原版產生函式；下一步是把排序結果直接接入兩個 mode 的計算流程，再追蹤整個季度何時呼叫這些函式。
