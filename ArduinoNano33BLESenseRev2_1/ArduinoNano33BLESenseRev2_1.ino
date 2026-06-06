#include <ArduinoBLE.h>
#include <Arduino_BMI270_BMM150.h>
#include <MadgwickAHRS.h>

#define SAMPLE_RATE_HZ 50
#define SEND_INTERVAL_MS 20

BLEService wristService("19B10000-E8F2-537E-4F6C-D104768A1214");

BLECharacteristic wristCharacteristic(
  "19B10001-E8F2-537E-4F6C-D104768A1214",
  BLERead | BLENotify,
  12
);

struct __attribute__((packed)) WristPacket {
  float roll;
  float pitch;
  float yaw;
};

Madgwick filter;
unsigned long lastSendTime = 0;

void setup() {
  Serial.begin(115200);
  delay(2000);

  if (!IMU.begin()) {
    Serial.println("IMU start failed");
    while (1);
  }

  filter.begin(SAMPLE_RATE_HZ);

  if (!BLE.begin()) {
    Serial.println("BLE start failed");
    while (1);
  }

  BLE.setLocalName("GolfWristNode");
  BLE.setAdvertisedService(wristService);

  wristService.addCharacteristic(wristCharacteristic);
  BLE.addService(wristService);

  WristPacket initPacket = {0, 0, 0};
  wristCharacteristic.writeValue((byte*)&initPacket, sizeof(initPacket));

  BLE.advertise();

  Serial.println("Wrist node ready");
}

void loop() {
  BLE.poll();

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

  if (millis() - lastSendTime >= SEND_INTERVAL_MS) {
    lastSendTime = millis();

    WristPacket packet;
    packet.roll = filter.getRoll();
    packet.pitch = filter.getPitch();
    packet.yaw = filter.getYaw();

    wristCharacteristic.writeValue((byte*)&packet, sizeof(packet));

    Serial.print("WR: ");
    Serial.print(packet.roll);
    Serial.print(", WP: ");
    Serial.print(packet.pitch);
    Serial.print(", WY: ");
    Serial.println(packet.yaw);
  }
}