#!/usr/bin/env python3
"""
CAN Code Generator with Whitelist Filter
結合「白名單過濾」與「cantools 官方內建 C 產生器」
"""

import cantools
import os
import sys

def main():
    # 獲取腳本所在目錄
    script_dir = os.path.dirname(os.path.abspath(__file__))
    
    # DBC 文件在腳本同目錄
    dbc_file = os.path.join(script_dir, 'BMS4.X_CANnetV1.08.dbc')
    
    # ==========================================
    # 在這裡新增想要解碼的 CAN ID 名稱
    # ==========================================
    WHITELIST = [
        'L2B_01Vextremum',
        'L2B_01VSig1',
    ]
    
    try:
        print(f"Loading DBC file: {dbc_file}")
        # 讀取 DBC 文件
        with open(dbc_file, 'r', encoding='utf-8', errors='ignore') as f:
            db = cantools.database.load_string(f.read())
            
        print(f"Original DBC loaded: {len(db.messages)} messages")
        
        # 1. 根據白名單過濾 db.messages
        filtered_messages = []
        for msg in db.messages:
            if msg.name in WHITELIST:
                filtered_messages.append(msg)
                
        # 覆蓋 db 中的訊息列表，這樣 cantools 就只會看到白名單裡的訊息
        # 在某些 cantools 版本中，messages 是唯讀屬性，必須修改底層的 _messages
        try:
            db.messages = filtered_messages
        except AttributeError:
            db._messages = filtered_messages
        print(f"Filtered DBC: {len(db.messages)} messages (based on whitelist)")
        
        if len(db.messages) == 0:
            print("Error: 沒有任何訊息符合白名單！請檢查 WHITELIST 名稱是否正確。")
            return 1
            
        # 2. 使用 cantools 官方內建的 C 產生器生成程式碼
        db_name = 'bms4_x_cannetv1_08'
        print("Generating C source using official cantools generator...")
        
        # 這裡為了相容不同的 cantools 版本（包含您專案中的 8.0.0 與最新版）
        header_content = ""
        source_content = ""
        
        if hasattr(db, 'generate_c_header') and hasattr(db, 'generate_c_source'):
            # 相容舊版 cantools (如 8.0.0) 的寫法
            try:
                header_content = db.generate_c_header(db_name)
                source_content = db.generate_c_source(db_name)
            except TypeError:
                header_content = db.generate_c_header()
                source_content = db.generate_c_source()
        else:
            # 相容新版 cantools 的寫法
            from cantools.database.can import c_source
            try:
                # 某些版本需要 fuzzer_source_name 參數
                header_content, source_content, _, _ = c_source.generate(
                    db, db_name, f"{db_name}.h", f"{db_name}.c", f"{db_name}_fuzzer.c"
                )
            except TypeError:
                # 如果有版本不需要這個參數，退回 4 個參數
                header_content, source_content, _, _ = c_source.generate(
                    db, db_name, f"{db_name}.h", f"{db_name}.c"
                )
            
        # 3. 寫入檔案
        # 為了不覆蓋舊的 v3 檔案，這裡輸出的檔案名可以加上 _whitelist 標記，或者直接輸出原名
        # 這裡設定直接覆蓋原本的 .h / .c 檔案，方便 ESP32 專案直接使用
        h_file = os.path.join(script_dir, f"{db_name}.h")
        c_file = os.path.join(script_dir, f"{db_name}.c")
        
        with open(h_file, 'w', encoding='utf-8') as f:
            f.write(header_content)
        print(f"{db_name}.h generated ({len(header_content)} bytes)")
        
        with open(c_file, 'w', encoding='utf-8') as f:
            f.write(source_content)
        print(f"{db_name}.c generated ({len(source_content)} bytes)")
        
        print("Code generation complete")
        return 0
        
    except Exception as e:
        print(f"❌ Error: {e}")
        import traceback
        traceback.print_exc()
        return 1

if __name__ == '__main__':
    sys.exit(main())
