#include <ArduinoBLE.h>
#include <Arduino_BMI270_BMM150.h>
#include <Arduino_HS300x.h>
#include <MadgwickAHRS.h>

#define SAMPLE_RATE_HZ 50
#define SEND_INTERVAL_MS 20

const char* WRIST_NAME = "GolfWristNode";
const char* WRIST_SERVICE_UUID = "19B10000-E8F2-537E-4F6C-D104768A1214";
const char* WRIST_CHAR_UUID = "19B10001-E8F2-537E-4F6C-D104768A1214";

struct __attribute__((packed)) WristPacket {
  float roll;
  float pitch;
  float yaw;
};

struct __attribute__((packed)) SensorPacket {
  float wr;
  float wp;
  float wy;
  float ar;
  float ap;
  float ay;
  float temp;
  float hum;
};

Madgwick filter;

float wristRoll = 0;
float wristPitch = 0;
float wristYaw = 0;

unsigned long lastSendTime = 0;

BLEDevice wristDevice;
BLECharacteristic wristChar;

void setup() {
  Serial.begin(115200);
  delay(2000);

  if (!IMU.begin()) {
    Serial.println("IMU start failed");
    while (1);
  }

  if (!HS300x.begin()) {
    Serial.println("HS300x temp/humidity start failed");
  }

  filter.begin(SAMPLE_RATE_HZ);

  if (!BLE.begin()) {
    Serial.println("BLE start failed");
    while (1);
  }

  Serial.println("Arm node ready");
  Serial.println("Scanning wrist node...");

  BLE.scanForName(WRIST_NAME);
}

void loop() {
  if (!wristDevice || !wristDevice.connected()) {
    connectToWrist();
  }

  readArmIMU();

  if (wristChar && wristChar.valueUpdated()) {
    WristPacket wristPacket;

    if (wristChar.valueLength() == sizeof(WristPacket)) {
      wristChar.readValue((byte*)&wristPacket, sizeof(wristPacket));

      wristRoll = wristPacket.roll;
      wristPitch = wristPacket.pitch;
      wristYaw = wristPacket.yaw;
    }
  }

  if (millis() - lastSendTime >= SEND_INTERVAL_MS) {
    lastSendTime = millis();

    SensorPacket packet;

    packet.wr = wristRoll;
    packet.wp = wristPitch;
    packet.wy = wristYaw;

    packet.ar = filter.getRoll();
    packet.ap = filter.getPitch();
    packet.ay = filter.getYaw();

    packet.temp = HS300x.readTemperature();
    packet.hum = HS300x.readHumidity();

    Serial.write(0xAA);
    Serial.write(0x55);
    Serial.write((byte*)&packet, sizeof(packet));
  }
}

void connectToWrist() {
  BLEDevice device = BLE.available();

  if (device) {
    if (device.localName() == WRIST_NAME) {
      BLE.stopScan();

      Serial.println("Wrist node found");
      Serial.println("Connecting...");

      if (device.connect()) {
        Serial.println("Connected to wrist node");

        if (device.discoverAttributes()) {
          wristChar = device.characteristic(WRIST_CHAR_UUID);

          if (wristChar) {
            wristChar.subscribe();
            wristDevice = device;
            Serial.println("Subscribed wrist characteristic");
          } else {
            Serial.println("Wrist characteristic not found");
            device.disconnect();
            BLE.scanForName(WRIST_NAME);
          }
        } else {
          Serial.println("Discover attributes failed");
          device.disconnect();
          BLE.scanForName(WRIST_NAME);
        }
      } else {
        Serial.println("Connect failed");
        BLE.scanForName(WRIST_NAME);
      }
    }
  }
}

void readArmIMU() {
  float ax, ay, az;
  float gx, gy, gz;
  float mx, my, mz;

  if (IMU.accelerationAvailable() &&
      IMU.gyroscopeAvailable() &&
      IMU.magneticFieldAvailable()) {

    IMU.readAcceleration(ax, ay, az);
    IMU.readGyroscope(gx, gy, gz);
    IMU.readMagneticField(mx, my, mz);

    filter.update(gx, gy, gz, ax, ay, az, mx, my, mz);
  }
}