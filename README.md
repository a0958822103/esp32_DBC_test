# ESP32 + MCP2515 DBC CAN Bus 測試專案

這是一個使用 ESP32 與 MCP2515 CAN 模組，結合 DBC 檔案自動生成 C 語言解碼程式的完整測試專案。本專案可用於驗證硬體通訊是否正常，以及由 DBC 轉換之封包「打包 (Pack) / 解包 (Unpack)」邏輯是否正確。

---

##  重要檔案介紹

本專案將發送 (TX) 與接收 (RX) 的測試程式分離，並包含自動生成程式碼的 Python 工具：

1. **`scripts/generate_can_code_whitelist.py` (DBC 轉 C 語言白名單工具)**
   * **用途**：讀取 `BMS4.X_CANnetV1.08.dbc` 檔案，並透過設定好的「白名單 (Whitelist)」過濾出只需要的 CAN ID。接著呼叫官方 `cantools` 庫生成極度精簡的 `bms4_x_cannetv1_08.c` 與 `.h` 檔案，大幅節省 ESP32 的 Flash 記憶體空間。
   
2. **`src/main_tx.cpp` (發送端測試程式)**
   * **用途**：模擬感測器或電池管理系統 (BMS)。程式會將設定好的物理數值 (例如 4.2V)，透過 `cantools` 生成的 `_pack` 函數編碼成 8 Bytes 的原始 CAN 封包，並每秒鐘透過 MCP2515 發送到 CAN 匯流排上。
   
3. **`src/main_rx.cpp` (接收端測試程式)**
   * **用途**：模擬監控儀表板。程式會持續監聽 MCP2515，一旦收到指定的 CAN ID，就會擷取其 8 Bytes 原始資料，並透過 `cantools` 生成的 `_unpack` 函數，將其還原為人類可讀的物理數值並印在終端機上。

---

##  環境需求與套件安裝

### 1. Python 環境 (用於生成解碼檔)
*   **Python**: 3.8 或以上版本
*   **套件**: `cantools`
    *   *版本要求*：建議安裝 `>= 42.0.0` 的版本 (以支援最新的 C 語言產生器 API)。
    *   *安裝指令*：`pip install cantools`

### 2. ESP32 / PlatformIO 環境 (用於硬體編譯)
*   **開發環境**: VSCode + PlatformIO 擴充套件
*   **硬體框架**: Arduino Framework (`framework = arduino`)
*   **依賴函式庫**: 
    *   `coryjfowler/mcp_can` (建議版本 `^1.5.1`)
    *   *(註：此函式庫已配置於 `platformio.ini` 中的 `lib_deps`，PlatformIO 會在編譯時自動下載安裝。)*

---

##  如何編譯與燒錄上傳

為了避免 TX 與 RX 程式同時存在導致 `setup()` / `loop()` 重複定義的編譯錯誤，本專案透過修改 `platformio.ini` 來動態決定要編譯哪一隻程式。

### 步驟 1：選擇要測試的模式
打開專案根目錄的 `platformio.ini` 檔案，找到 `build_src_filter` 設定：

*   **若要測試發送 (編譯 `main_tx.cpp`)**，請這樣設定：
    ```ini
    build_src_filter = +<*> -<main_rx.cpp>
    ; build_src_filter = +<*> -<main_tx.cpp>
    ```

*   **若要測試接收 (編譯 `main_rx.cpp`)**，請這樣設定：
    ```ini
    ; build_src_filter = +<*> -<main_rx.cpp>
    build_src_filter = +<*> -<main_tx.cpp>
    ```

### 步驟 2：燒錄與監控
1. 將 ESP32 透過 USB 連接至電腦。
2. 點擊 VSCode 左下角 PlatformIO 工具列的 **打勾圖示 (Build)** 確保編譯成功。
3. 點擊 **右箭頭圖示 (Upload)** 將程式燒錄至 ESP32。
4. 點擊 **插頭圖示 (Serial Monitor)** 打開序列埠監控視窗 (預設 Baud Rate 為 `115200`) 觀察輸出。

---

##  預期效果

### 情況 A：執行 TX 發送測試
*   **前提條件**：CAN 匯流排上必須連接 USBCAN PRO II (或其它設備)，且監控軟體 (如 ZCANPRO) 必須設定為 **500kbps** 與 **正常模式 (Normal Mode)** 以提供 ACK 應答。
*   **終端機輸出**：會印出轉換後的原始 8 Bytes 資料，並顯示 ` Message transmitted successfully via MCP2515`。
*   **ZCANPRO 畫面**：會即時收到 ID 為 `1810F401` 與 `1811F401` 的 CAN 封包。

### 情況 B：執行 RX 接收測試
*   **前提條件**：ESP32 處於接收狀態，並由電腦端透過 ZCANPRO 軟體的「發送區」，手動輸入並發送 ID 為 `1810F401`，DLC 為 8，且帶有 Hex 資料的擴展幀。
*   **終端機輸出**：
    會印出 ` 收到 CAN 封包!`，接著顯示解碼成功，並列出轉換後的真實物理數值 (例如 `L2B_UCellHi1: 4200 (=> 4.200 V)`)。

---

##  常見硬體除錯提示 (Troubleshooting)

若發現 **RX 正常但 TX 失敗** (終端機顯示 Failed to transmit)：
1.  檢查 ZCANPRO 是否誤開了「只聽模式 (Listen Only / Passive)」，導致 MCP2515 收不到 ACK 而塞爆發送緩衝區。
2.  確認 MCP2515 模組上的石英震盪器是否為 `8MHz`，若為 `16MHz`，需將程式內的 `MCP_8MHZ` 更改為 `MCP_16MHZ`。
3.  確認 CAN_H 與 CAN_L 線路上有正確接入 120 歐姆的終端電阻。
