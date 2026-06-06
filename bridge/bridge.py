import struct
import sqlite3
import datetime
import time
from pathlib import Path

import serial
import paho.mqtt.client as mqtt

SERIAL_PORT = "COM8"  # 根據裝置管理器修改
BAUDRATE = 115200
PACKET_FORMAT = "<ffffffff"
PACKET_SIZE = struct.calcsize(PACKET_FORMAT)
START_BYTES = b"\xAA\x55"
MQTT_BROKER = "localhost"
MQTT_PORT = 1883
MQTT_TOPIC = "golf/sensor_data"
BASE_DIR = Path(__file__).resolve().parent
DB_FILE = BASE_DIR / "sensor_data.db"

mqtt_client = mqtt.Client()
mqtt_client.connect(MQTT_BROKER, MQTT_PORT, 60)
mqtt_client.loop_start()


def init_db():
    DB_FILE.parent.mkdir(parents=True, exist_ok=True)
    conn = sqlite3.connect(DB_FILE)
    cursor = conn.cursor()
    cursor.execute(
        "CREATE TABLE IF NOT EXISTS sensor_data ("
        "timestamp TEXT, wr REAL, wp REAL, wy REAL, ar REAL, ap REAL, ay REAL, temp REAL, hum REAL)"
    )
    conn.commit()
    conn.close()


def save_to_db(values):
    conn = sqlite3.connect(DB_FILE)
    cursor = conn.cursor()
    cursor.execute(
        "INSERT INTO sensor_data VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)",
        [datetime.datetime.utcnow().isoformat()] + list(values),
    )
    conn.commit()
    conn.close()


def parse_packet(data):
    if len(data) != PACKET_SIZE:
        raise ValueError(f"封包長度錯誤: {len(data)} bytes，預期 {PACKET_SIZE} bytes")
    return struct.unpack(PACKET_FORMAT, data)


def process_packet(values):
    wr, wp, wy, ar, ap, ay, temp, hum = values
    payload = ",".join(f"{v:.6f}" for v in values)

    print(
        "✓ 接收 32 bytes 封包: "
        f"wr={wr:.2f}, wp={wp:.2f}, wy={wy:.2f}, "
        f"ar={ar:.2f}, ap={ap:.2f}, ay={ay:.2f}, "
        f"temp={temp:.2f}, hum={hum:.2f}"
    )

    mqtt_client.publish(MQTT_TOPIC, payload)
    save_to_db(values)
    print(f"✓ 已發送到 MQTT: {MQTT_TOPIC}")


def read_serial_loop():
    print(f"=== USB Serial Bridge 開始 ({SERIAL_PORT} @ {BAUDRATE}) ===")
    try:
        ser = serial.Serial(SERIAL_PORT, BAUDRATE, timeout=1)
        print(f"成功連接到 {SERIAL_PORT} (手臂節點)")
        print("Waiting for binary packets...")
    except serial.SerialException as e:
        print(f"❌ 無法開啟 Serial 埠 {SERIAL_PORT}: {e}")
        return
    except Exception as e:
        print(f"❌ 無法開啟 Serial 埠 {SERIAL_PORT}: {e}")
        return

    try:
        while True:
            b1 = ser.read(1)
            if b1 != START_BYTES[:1]:
                continue

            b2 = ser.read(1)
            if b2 != START_BYTES[1:2]:
                continue

            data = ser.read(PACKET_SIZE)
            if len(data) != PACKET_SIZE:
                print(f"⚠️ 讀取到不完整封包: {len(data)} bytes")
                continue

            try:
                values = parse_packet(data)
                process_packet(values)
            except struct.error as e:
                print(f"❌ 解碼錯誤: {e}，原始資料: {data.hex()}")
            except Exception as e:
                print(f"❌ 處理封包時出錯: {type(e).__name__}: {e}")
    except KeyboardInterrupt:
        print("=== 已停止 Serial 讀取 ===")
    finally:
        ser.close()


def main():
    init_db()
    read_serial_loop()


if __name__ == "__main__":
    main()
