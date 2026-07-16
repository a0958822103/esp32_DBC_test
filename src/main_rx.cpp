#include <Arduino.h>
#include <SPI.h>
#include <mcp_can.h>

extern "C" {
#include "bms4_x_cannetv1_08.h"
}

// 定義 MCP2515 的 SPI CS (Chip Select) 腳位
const int SPI_CS_PIN = 5;
MCP_CAN CAN(SPI_CS_PIN);

// L2B_01Vextremum 訊息 ID
#define L2B_01VEXTREMUM_ID 0x1810F401

void setup() {
  Serial.begin(115200);
  while (!Serial);

  Serial.println("========================================");
  Serial.println("=== CAN RX (Receive) Test (MCP2515) ====");
  Serial.println("========================================");

  // 初始化 MCP2515
  if (CAN.begin(MCP_ANY, CAN_500KBPS, MCP_8MHZ) == CAN_OK) {
    Serial.println("MCP2515 Initialized Successfully!");
  } else {
    Serial.println("Error Initializing MCP2515...");
    while (1);
  }

  // 設定為正常工作模式，開始接收封包
  CAN.setMode(MCP_NORMAL);
}

void loop() {
  // 檢查 MCP2515 的硬體緩衝區是否有收到新封包
  if (CAN_MSGAVAIL == CAN.checkReceive()) {
    long unsigned int rxId;
    unsigned char len = 0;
    unsigned char rxBuf[8];

    // 讀取封包到 rxBuf 中
    CAN.readMsgBuf(&rxId, &len, rxBuf);

    // 過濾掉擴展幀 (29-bit) 可能干擾的特殊高位元旗標
    uint32_t maskedId = rxId & 0x1FFFFFFF; 

    if (maskedId == L2B_01VEXTREMUM_ID) {
      Serial.println("\n[RX] 收到 L2B_01Vextremum 封包！");
      
      // 宣告解碼結構體並呼叫 unpack 函數
      struct bms4_x_cannetv1_08_l2_b_01_vextremum_t rx_data_1;
      bms4_x_cannetv1_08_l2_b_01_vextremum_unpack(&rx_data_1, rxBuf, len);

      // 印出物理數值
      Serial.printf("    L2B_UCellHi1: %d (=> %.3f V)\n", rx_data_1.l2_b_u_cell_hi1, rx_data_1.l2_b_u_cell_hi1 * 0.001);
      Serial.printf("    L2B_UCellLo1: %d (=> %.3f V)\n", rx_data_1.l2_b_u_cell_lo1, rx_data_1.l2_b_u_cell_lo1 * 0.001);
      Serial.printf("    L2B_UMdl1: %d (=> %.2f V)\n", rx_data_1.l2_b_u_mdl1, rx_data_1.l2_b_u_mdl1 * 0.01);
      Serial.printf("    L2B_UCellHiNr1: %d\n", rx_data_1.l2_b_u_cell_hi_nr1);
      Serial.printf("    L2B_UCellLNr1: %d\n", rx_data_1.l2_b_u_cell_l_nr1);
      Serial.printf("    L2B_LifeUExtremum1: %d\n", rx_data_1.l2_b_life_u_extremum1);
      
    } 
    else if (maskedId == BMS4_X_CANNETV1_08_L2_B_01_V_SIG1_FRAME_ID) {
      Serial.println("\n[RX] 收到 L2B_01VSig1 封包！");
      
      struct bms4_x_cannetv1_08_l2_b_01_v_sig1_t rx_data_2;
      bms4_x_cannetv1_08_l2_b_01_v_sig1_unpack(&rx_data_2, rxBuf, len);

      Serial.printf("    Cell1_01: %d (=> %.3f V)\n", rx_data_2.l2_b_u_cell1_nr01, rx_data_2.l2_b_u_cell1_nr01 * 0.001);
      Serial.printf("    Cell1_02: %d (=> %.3f V)\n", rx_data_2.l2_b_u_cell1_nr02, rx_data_2.l2_b_u_cell1_nr02 * 0.001);
      Serial.printf("    Cell1_03: %d (=> %.3f V)\n", rx_data_2.l2_b_u_cell1_nr03, rx_data_2.l2_b_u_cell1_nr03 * 0.001);
      Serial.printf("    Cell1_04: %d (=> %.3f V)\n", rx_data_2.l2_b_u_cell1_nr04, rx_data_2.l2_b_u_cell1_nr04 * 0.001);
    } 
    else {
      // 收到不認識的 ID，印出來幫助除錯
      Serial.printf("[RX] 收到未知封包 ID: 0x%X\n", maskedId);
    }
  }
}