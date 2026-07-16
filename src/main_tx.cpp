#include <Arduino.h>
#include <SPI.h>
#include <mcp_can.h>

extern "C" {
#include "bms4_x_cannetv1_08.h"
}

// 定義 MCP2515 的 SPI CS (Chip Select) 腳位
// 請根據您實際 ESP32 上的接線進行修改 (通常可以用 GPIO 5)
const int SPI_CS_PIN = 5;

// 建立 MCP2515 實體
MCP_CAN CAN(SPI_CS_PIN);

// L2B_01Vextremum 訊息 ID
#define L2B_01VEXTREMUM_ID 0x1810F401

void setup() {
  Serial.begin(115200);
  while (!Serial)
    ;

  Serial.println("========================================");
  Serial.println("=== CAN TX Test Started (MCP2515) ===");
  Serial.printf("Message: L2B_01Vextremum\nCAN ID: 0x%X\n", L2B_01VEXTREMUM_ID);
  Serial.println("========================================");

  // 初始化 MCP2515
  // 參數 1: MCP_ANY 代表不管怎樣都進入設定模式
  // 參數 2: CAN_500KBPS
  // 參數 3: MCP_8MHZ
  if (CAN.begin(MCP_ANY, CAN_500KBPS, MCP_8MHZ) == CAN_OK) {
    Serial.println("MCP2515 Initialized Successfully!");
  } else {
    Serial.println("Error Initializing MCP2515...");
    while (1)
      ; // 初始化失敗就卡在這裡
  }

  // 設定為正常工作模式 (才能發送和接收)
  CAN.setMode(MCP_NORMAL);
}

int cycle = 0;

void loop() {
  uint8_t buffer[8];

  if (cycle % 2 == 0) {
    // ==========================================
    // 發送 L2B_01Vextremum 測試封包
    // ==========================================
    Serial.println("\n----------------------------------------");
    Serial.printf("[Cycle %d] Sending L2B_01Vextremum (ID: 0x%X)\n", cycle,
                  L2B_01VEXTREMUM_ID);

    struct bms4_x_cannetv1_08_l2_b_01_vextremum_t tx_data_1;

    // 賦值
    tx_data_1.l2_b_u_cell_hi1 = 4200;             // 4.2V (4200 * 0.001)
    tx_data_1.l2_b_u_cell_lo1 = 3800;             // 3.8V (3800 * 0.001)
    tx_data_1.l2_b_u_mdl1 = 50500;                // 50.5V (50500 * 0.01)
    tx_data_1.l2_b_u_cell_hi_nr1 = 12;            // 最高壓單格編號
    tx_data_1.l2_b_u_cell_l_nr1 = 8;              // 最低壓單格編號
    tx_data_1.l2_b_life_u_extremum1 = cycle % 16; // 循環計數

    // 打包
    bms4_x_cannetv1_08_l2_b_01_vextremum_pack(buffer, &tx_data_1,
                                              sizeof(buffer));

    // 在終端機列印發送內容，方便比對
    Serial.print("  Raw CAN bytes: ");
    for (int i = 0; i < 8; i++) {
      Serial.printf("%02X ", buffer[i]);
    }
    Serial.println();

    Serial.println("  Data values:");
    Serial.printf("    L2B_UCellHi1: %d (=> %.3f V)\n",
                  tx_data_1.l2_b_u_cell_hi1, tx_data_1.l2_b_u_cell_hi1 * 0.001);
    Serial.printf("    L2B_UCellLo1: %d (=> %.3f V)\n",
                  tx_data_1.l2_b_u_cell_lo1, tx_data_1.l2_b_u_cell_lo1 * 0.001);
    Serial.printf("    L2B_UMdl1: %d (=> %.2f V)\n", tx_data_1.l2_b_u_mdl1,
                  tx_data_1.l2_b_u_mdl1 * 0.01);
    Serial.printf("    L2B_UCellHiNr1: %d\n", tx_data_1.l2_b_u_cell_hi_nr1);
    Serial.printf("    L2B_UCellLNr1: %d\n", tx_data_1.l2_b_u_cell_l_nr1);
    Serial.printf("    L2B_LifeUExtremum1: %d\n",
                  tx_data_1.l2_b_life_u_extremum1);

    // 發送
    byte sndStat = CAN.sendMsgBuf(L2B_01VEXTREMUM_ID, 1, 8, buffer);
    if (sndStat == CAN_OK) {
      Serial.println("  Message transmitted successfully via MCP2515");
    } else {
      Serial.println("  Failed to transmit message");
    }

  } else {
    // ==========================================
    // 發送 L2B_01VSig1 測試封包
    // ==========================================
    Serial.println("\n----------------------------------------");
    Serial.printf("[Cycle %d] Sending L2B_01VSig1 (ID: 0x%X)\n", cycle,
                  BMS4_X_CANNETV1_08_L2_B_01_V_SIG1_FRAME_ID);

    struct bms4_x_cannetv1_08_l2_b_01_v_sig1_t tx_data_2;

    // 賦值 (給一些測試假資料)
    tx_data_2.l2_b_u_cell1_nr01 = 4001;  // 電芯1電壓 (4.001V)
    tx_data_2.l2_b_u_cell1_nr01_vld = 1; // 資料有效

    tx_data_2.l2_b_u_cell1_nr02 = 4002;  // 電芯2電壓 (4.002V)
    tx_data_2.l2_b_u_cell1_nr02_vld = 1; // 資料有效

    tx_data_2.l2_b_u_cell1_nr03 = 4003;  // 電芯3電壓 (4.003V)
    tx_data_2.l2_b_u_cell1_nr03_vld = 1; // 資料有效

    tx_data_2.l2_b_u_cell1_nr04 = 4004;  // 電芯4電壓 (4.004V)
    tx_data_2.l2_b_u_cell1_nr04_vld = 1; // 資料有效

    // 打包
    bms4_x_cannetv1_08_l2_b_01_v_sig1_pack(buffer, &tx_data_2, sizeof(buffer));

    // 在終端機列印發送內容，方便比對
    Serial.print("  Raw CAN bytes: ");
    for (int i = 0; i < 8; i++) {
      Serial.printf("%02X ", buffer[i]);
    }
    Serial.println();

    Serial.println("  Data values:");
    Serial.printf("    Cell1_01: %d (=> %.3f V), Valid: %d\n",
                  tx_data_2.l2_b_u_cell1_nr01,
                  tx_data_2.l2_b_u_cell1_nr01 * 0.001,
                  tx_data_2.l2_b_u_cell1_nr01_vld);
    Serial.printf("    Cell1_02: %d (=> %.3f V), Valid: %d\n",
                  tx_data_2.l2_b_u_cell1_nr02,
                  tx_data_2.l2_b_u_cell1_nr02 * 0.001,
                  tx_data_2.l2_b_u_cell1_nr02_vld);
    Serial.printf("    Cell1_03: %d (=> %.3f V), Valid: %d\n",
                  tx_data_2.l2_b_u_cell1_nr03,
                  tx_data_2.l2_b_u_cell1_nr03 * 0.001,
                  tx_data_2.l2_b_u_cell1_nr03_vld);
    Serial.printf("    Cell1_04: %d (=> %.3f V), Valid: %d\n",
                  tx_data_2.l2_b_u_cell1_nr04,
                  tx_data_2.l2_b_u_cell1_nr04 * 0.001,
                  tx_data_2.l2_b_u_cell1_nr04_vld);

    // 發送
    byte sndStat = CAN.sendMsgBuf(BMS4_X_CANNETV1_08_L2_B_01_V_SIG1_FRAME_ID, 1,
                                  8, buffer);
    if (sndStat == CAN_OK) {
      Serial.println("  Message transmitted successfully via MCP2515");
    } else {
      Serial.println("  Failed to transmit message");
    }
  }

  cycle++;

  // 每 1 秒發送一次
  delay(1000);
}
