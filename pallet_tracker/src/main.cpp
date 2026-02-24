#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

#define LED_PIN 2

// ============================================================================
// ZONE BLE UUIDs - Keep consistent across all zone broadcasters
// ============================================================================
#define SERVICE_UUID "42c90dc6-8f96-4e18-bc5f-4109762b7eec"

int scanTime = 5; // In seconds
BLEScan *pBLEScan;

struct ZoneCandidate
{
  std::string zoneId;
  std::string name;
  int rssi;
};

ZoneCandidate bestZone;
bool zoneFound = false;

class MyAdvertisedDeviceCallbacks : public BLEAdvertisedDeviceCallbacks
{
  void onResult(BLEAdvertisedDevice advertisedDevice)
  {
    if (!advertisedDevice.haveServiceUUID() ||
        !advertisedDevice.isAdvertisingService(BLEUUID(SERVICE_UUID)))
    {
      return;
    }

    Serial.printf("[FOUND] %s\n", advertisedDevice.toString().c_str());
    int rssi = advertisedDevice.getRSSI();

    if (advertisedDevice.haveManufacturerData())
    {
      String zoneID = advertisedDevice.getManufacturerData().c_str();

      Serial.printf("[ZONE] %s RSSI: %d dBm\n", zoneID.c_str(), rssi);
      if (!zoneFound || rssi > bestZone.rssi)
      {
        bestZone.name = advertisedDevice.getName();
        bestZone.zoneId = zoneID.c_str();
        bestZone.rssi = rssi;
        zoneFound = true;
      }
    }
    else
    {
      Serial.println("[ZONE] No Manufacturer Data found");
      return;
    }
  }
};

void scanForZones()
{
  zoneFound = false;
  bestZone = {};

  Serial.println("\n[SCAN] Scanning for zone broadcasters...");

  BLEScanResults results = pBLEScan->start(scanTime, false);
  pBLEScan->clearResults();

  if (zoneFound)
  {
    Serial.println("\n[ZONE SELECTED]");
    Serial.printf("Zone ID: %s\n", bestZone.zoneId.c_str());
    Serial.printf("Name: %s\n", bestZone.name.c_str());
    Serial.printf("RSSI: %d dBm\n", bestZone.rssi);

    digitalWrite(LED_PIN, HIGH);
    delay(200);
    digitalWrite(LED_PIN, LOW);
  }
  else
  {
    Serial.println("[SCAN] No zone broadcasters found");
  }
}

void setup()
{
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n========================================");
  Serial.println("  ESP32 BLE Pallet Zone Scanner v1.0");
  Serial.println("========================================\n");

  BLEDevice::init("ZONE_SCANNER");
  pBLEScan = BLEDevice::getScan(); // create new scan
  pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
  pBLEScan->setActiveScan(true);
  pBLEScan->setInterval(100);
  pBLEScan->setWindow(99);
  pinMode(LED_PIN, OUTPUT);

  Serial.println("Setup complete, starting scan...");
}

void loop()
{
  scanForZones();
  delay(2000);
}
