# IMU WED - Golf Arm Sensor System

## 系統架構

```
┌─────────────────────────────────────────────────────────────┐
│                   手腕感應器 (WristSensor)                    │
│        Arduino Nano 33 BLE Sense Rev2 #2                   │
│  - BMI270/BMM150 IMU                                        │
│  - 發送 3 float (Roll, Pitch, Yaw)                          │
│  - UUID: 19b10000-e8f2-537e-4f6c-d104768a1214             │
└─────────────┬───────────────────────────────────────────────┘
              │ BLE Notify (12 bytes)
              │ 
┌─────────────▼───────────────────────────────────────────────┐
│                   手臂感應器 (ArmSensor_Hub)                  │
│        Arduino Nano 33 BLE Sense Rev2 #1                   │
│  - BMI270/BMM150 IMU                                        │
│  - HS3003 溫濕度感應器                                       │
│  - Central: 連接手腕，讀取數據                               │
│  - Peripheral: 組合 8 float 發送給 PC                      │
│  - UUID: 20b10000-e8f2-537e-4f6c-d104768a1214             │
└─────────────┬───────────────────────────────────────────────┘
              │ BLE Notify (32 bytes)
              │
┌─────────────▼───────────────────────────────────────────────┐
│                   Python Bridge (PC)                         │
│                    bridge.py                                 │
│  - 連接手臂感應器                                            │
│  - 接收完整的 SensorPacket (8 float)                        │
│  - 推送至 MQTT Broker                                       │
└─────────────┬───────────────────────────────────────────────┘
              │ MQTT 發佈
              │
┌─────────────▼───────────────────────────────────────────────┐
│              MQTT Broker (Mosquitto)                         │
│  Topics:                                                    │
│  - golf/wrist/roll, pitch, yaw                             │
│  - golf/arm/roll, pitch, yaw                               │
│  - golf/env/temp, humidity                                 │
└─────────────────────────────────────────────────────────────┘
```

## 硬體

### 手腕端 (WristSensor)
- Arduino Nano 33 BLE Sense Rev2
- BMI270 加速度計/陀螺儀
- BMM150 磁力計
- Madgwick AHRS 姿態融合
- 發送 3 個 Euler 角 (Roll, Pitch, Yaw)

### 手臂端 (ArmSensor_Hub)
- Arduino Nano 33 BLE Sense Rev2
- BMI270 加速度計/陀螺儀
- BMM150 磁力計
- HS3003 溫濕度感應器
- 作為 BLE Central 連接手腕
- 作為 BLE Peripheral 發送組合資料

### 電腦端
- Windows/Linux/macOS
- Mosquitto MQTT Broker
- Python 3.13+

## 資料格式

### 手腕 → 手臂 (12 bytes)
```
struct WristData {
  float roll;   // 翻滾角 (degrees)
  float pitch;  // 俯仰角 (degrees)
  float yaw;    // 偏航角 (degrees)
}
```

### 手臂 → 電腦 (32 bytes)
```
struct SensorPacket {
  float wr, wp, wy;  // 手腕: 翻滾、俯仰、偏航
  float ar, ap, ay;  // 手臂: 翻滾、俯仰、偏航
  float temp, hum;   // 溫度 (°C)、濕度 (%)
}
```

## 安裝與設置

### 1. Arduino 上傳

**手腕端 (WristSensor):**
```bash
# 打開 Arduino IDE
# 檔案 → 開啟 → ArduinoNano33BLESenseRev2_2.ino
# 選擇主機板: Arduino Nano 33 BLE Sense (Rev2)
# 上傳代碼
```

**手臂端 (ArmSensor_Hub):**
```bash
# 檔案 → 開啟 → ArduinoNano33BLESenseRev2_1.ino
# 選擇主機板: Arduino Nano 33 BLE Sense (Rev2)
# 上傳代碼
```

### 2. 安裝 Python 依賴

```bash
pip install -r bridge/requirements.txt
```

### 3. 設置 MQTT Broker

```bash
# Ubuntu/Debian
sudo apt-get install mosquitto

# macOS
brew install mosquitto

# Windows (Chocolatey)
choco install mosquitto

# 啟動 Mosquitto
mosquitto -d
```

## 執行

### 1. 啟動 Arduino 設備

- 連接兩個 Arduino Nano 33 BLE Sense Rev2
- 手腕端應該開始廣播 "WristSensor"
- 手臂端應該開始掃描並連接手腕

### 2. 啟動 Python Bridge

```bash
python bridge/bridge.py
```

程式輸出範例：
```
=== BLE Bridge 開始 ===
正在掃描藍牙設備...
發現: ArmSensor_Hub | AA:BB:CC:DD:EE:FF
✓ 找到目標設備: ArmSensor_Hub

✓ 已連線到 AA:BB:CC:DD:EE:FF
  當前 MTU: 23 bytes
  嘗試配對以支援更大的 MTU...
  ✓ 配對成功
  配對後 MTU: 247 bytes
✓ 找到服務: 20b10000-e8f2-537e-4f6c-d104768a1214
✓ 找到特徵: 20b10001-e8f2-537e-4f6c-d104768a1214
✓ 已啟用通知，接收 60 秒...
✓ 手腕: R=-12.34° P= 45.67° Y=123.45° | 手臂: R=  1.23° P= -5.67° Y=  90.12° | T=25.0°C H=50.0%
```

### 3. 訂閱 MQTT 數據

```bash
mosquitto_sub -t "golf/#"
```

## 疑難排除

### 手腕無法連接到手臂（最常見的問題）

**症狀：** 手臂顯示 "⏳ 重新掃描手腕..." 或 "❌ 未找到手腕感應器"

**解決步驟：**

1. **檢查手腕設備是否運行**
   - 打開 Arduino IDE 的序列監視器（9600 baud）
   - 應該看到：`✓ 手腕感應器啟動`
   - 每 5 秒看到一行：`✓ 已發送 X 次 | 數據: ...`

2. **檢查藍牙信號強度**
   - 確保兩個 Arduino 距離在 1 米內
   - 避免金屬和干擾物

3. **檢查設備名稱**
   - 手腕設備名稱必須是 `WristSensor`（區分大小寫）
   - 檢查代碼：`BLE.setLocalName("WristSensor");`

4. **重置 BLE 模塊**
   ```
   - 拔掉 USB 線
   - 等待 5 秒
   - 重新插入
   - 等待設備初始化（看到消息後）
   - 然後上傳手臂端代碼
   ```

5. **檢查 Serial 輸出**
   ```
   手腕端應顯示：
   ✓ 手腕感應器啟動
   ✓ 已發送 250 次 | 數據: ...
   
   手臂端應顯示：
   手臂感應器啟動，掃描手腕中...
   ⏳ 重新掃描手腕...
   開始掃描 UUID: 19b10000-e8f2-537e-4f6c-d104768a1214
   發現設備: WristSensor | AA:BB:CC:DD:EE:FF
   ✓ 匹配手腕感應器: AA:BB:CC:DD:EE:FF
   ✓ BLE 連接成功
   ...
   ✓ 訂閱成功
   ```

### 手腕數據超時（接收不到手腕數據）

**症狀：** 序列監視器顯示 `⚠️  手腕數據超時（無數據 > 2秒）`

**原因和解決方案：**

1. **手腕感應器未發送數據**
   - 查看手腕序列監視器
   - 如果沒看到 `✓ 已發送 X 次`
   - 檢查 IMU 是否初始化成功
   - 嘗試重新上傳手腕代碼

2. **訂閱失敗**
   - 查看手臂序列監視器
   - 如果看到 `❌ 特徵無法訂閱`
   - 嘗試配對設備（Windows 設置 → 藍牙）
   - 重新上傳代碼

3. **數據包大小問題**
   - 手腕發送 12 bytes，手臂發送 32 bytes
   - Python 會自動調整 MTU
   - 如果看到 `❌ 數據包不完整` 檢查網橋輸出

### 找不到手臂設備 (Python Bridge)

**症狀：** `❌ 未找到設備，請確認 Arduino 已開啟`

**解決步驟：**

1. **確認手臂設備在廣播**
   ```bash
   python bridge/scanner.py
   ```
   應該看到 `ArmSensor_Hub` 在列表中

2. **確認 IMU 初始化**
   - 查看序列監視器
   - 應該看到 `IMU 初始化成功!`

3. **重新上傳代碼**
   ```
   - 選擇正確的主機板
   - 選擇正確的 COM 埠
   - 上傳代碼
   ```

### 接收不到完整資料 (32 bytes)

**症狀：** Python 顯示 `❌ 數據包不完整（XX bytes，預期 32 bytes）`

**解決方案：**

1. **MTU 自動調整**
   - Python 會自動配對以增加 MTU
   - 查看輸出：`✓ 配對成功` / `配對後 MTU: XXX bytes`

2. **手動配對（Windows）**
   ```
   1. 設定 → 藍牙 → 設備
   2. 移除 "ArmSensor_Hub"
   3. 重新掃描
   4. 配對後再執行 bridge.py
   ```

3. **GATT 緩衝區問題**
   - 增加 Arduino 端特徵大小
   ```cpp
   BLECharacteristic mainChar(..., sizeof(SensorPacket) * 2);
   ```

### IMU 感應器失敗

**症狀：** 序列監視器顯示 `⚠️  感應器狀態: 加速度計失敗, ...`

**解決方案：**

1. **檢查 I2C 連接**
   - 確認 SDA/SCL 線接正確
   - 試試不同的 USB 線

2. **重新燒錄驅動**
   ```
   Arduino IDE → 工具 → 燒錄開發者...
   ```

3. **更新庫版本**
   ```
   Arduino IDE → 庫管理員
   搜尋並更新：
   - ArduinoBLE
   - Arduino BMI270/BMM150
   - MadgwickAHRS
   ```

### MQTT 未連接

**症狀：** Python 運行但 MQTT 主題無數據

**解決步驟：**

1. **測試 Mosquitto**
   ```bash
   mosquitto_sub -t "golf/#" -v
   ```
   應該看到主題列表

2. **檢查連接設置**
   ```python
   # bridge.py
   mqtt_client.connect("localhost", 1883, 60)
   ```
   改為實際的 MQTT Broker 地址

3. **查看 Python 輸出**
   ```
   ✓ 已發送 8 個通道至 MQTT
   ```

## 進階除錯

### 啟用詳細日誌

**手臂端 Arduino：**
```cpp
Serial.println("調試信息");
delay(100); // 等待序列傳輸
```

**Python：**
```python
import logging
logging.basicConfig(level=logging.DEBUG)
```

### 使用藍牙嗅探工具

Windows：
```
nrf Connect → 掃描 → 選擇 ArmSensor_Hub
```

Linux：
```bash
bluetoothctl
scan on
devices
```

## 開發與擴展

### 修改感應器更新頻率
在 Arduino 代碼中修改 `delay()`：
```cpp
delay(20); // 50 Hz (20 ms)
delay(10); // 100 Hz (10 ms)
```

### 新增自訂感應器
在 `bridge/bridge.py` 中擴展 `SensorPacket` 結構體：
```python
# 在 Arduino 中：添加到 struct
// 新增欄位

# 在 Python 中：更新解碼
values = struct.unpack('Nf', data)  # N = float 個數
```

### 資料可視化
使用 MQTT 數據連接到：
- **Node-RED**: 可視化儀表板
- **Grafana**: 時間序列資料庫
- **Custom Python Dashboard**: 即時繪圖

## 版本歷史

- v1.0 (2026-06-05): 初始版本，支援雙 Arduino 配置
  - 手腕 IMU 感應器
  - 手臂 IMU + 溫濕度感應器
  - MQTT 推送

"# IMU"  
