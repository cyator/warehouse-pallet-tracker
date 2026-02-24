/**
 * ESP32 BLE Zone Broadcaster - Robust Warehouse Implementation
 *
 * This BLE server advertises its zone location so pallet-mounted ESP32 devices
 * can identify which warehouse zone they are in.
 *
 * Features:
 * -
 */

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>

// ============================================================================
// CONFIGURATION - Modify these for each zone
// ============================================================================
#define ZONE_ID "ZONE_B1"   // Unique zone identifier
#define DEVICE_NAME "ZB_B1" // Short BLE device name (max ~20 chars)

// ============================================================================
// BLE UUIDs - Keep consistent across all zone broadcasters
// ============================================================================
#define SERVICE_UUID "42c90dc6-8f96-4e18-bc5f-4109762b7eec"
#define CHARACTERISTIC_UUID "188cdad5-52c1-4f90-bd59-cd792ebafa7e"

// ============================================================================
// OPERATIONAL PARAMETERS
// ============================================================================
#define STATUS_LED_PIN 2 // Built-in LED for status indication

enum LedState
{
  LED_OFF,
  LED_ADVERTISING,
  LED_FAULT
};

class StatusLED
{
public:
  StatusLED(uint8_t pin) : _pin(pin) {}

  void begin()
  {
    pinMode(_pin, OUTPUT);
    digitalWrite(_pin, LOW);
  }

  void setState(LedState state)
  {
    _state = state;
    _lastToggle = millis();
    _ledOn = false;
  }

  void update()
  {
    unsigned long now = millis();

    switch (_state)
    {

    case LED_ADVERTISING:
      digitalWrite(_pin, HIGH);
      break;

    case LED_FAULT:
      blink(now, 100);
      break;

    case LED_OFF:
    default:
      digitalWrite(_pin, LOW);
      break;
    }
  }

private:
  uint8_t _pin;
  LedState _state = LED_OFF;
  unsigned long _lastToggle = 0;
  bool _ledOn = false;

  void blink(unsigned long now, unsigned long interval)
  {
    if (now - _lastToggle >= interval)
    {
      _ledOn = !_ledOn;
      digitalWrite(_pin, _ledOn);
      _lastToggle = now;
    }
  }
};

bool initBLE()
{
  try
  {

    Serial.println("[INIT] Initializing BLE ...");

    BLEDevice::init(DEVICE_NAME);

    // Create the BLE Server
    BLEServer *pServer = BLEDevice::createServer();

    // Create the BLE Service
    BLEService *pService = pServer->createService(SERVICE_UUID);

    // Create a BLE Characteristic
    BLECharacteristic *pCharacteristic = pService->createCharacteristic(
        CHARACTERISTIC_UUID,
        BLECharacteristic::PROPERTY_READ |
            BLECharacteristic::PROPERTY_NOTIFY);
    // Create Zone ID Characteristic
    pCharacteristic->setValue(ZONE_ID);

    // Start the service
    pService->start();

    // Start advertising
    BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(SERVICE_UUID);
    pAdvertising->setScanResponse(true);
    pAdvertising->setMinPreferred(0x06); // functions that help with iPhone connections issue
    pAdvertising->setMinPreferred(0x12);

    // Set ZONEID as custom advertisement data
    BLEAdvertisementData advData;
    advData.setFlags(0x06); // General discoverable + BR/EDR not supported
    advData.setManufacturerData(ZONE_ID);
    pAdvertising->setAdvertisementData(advData);

    BLEDevice::startAdvertising();

    Serial.println("[INIT] BLE initialization complete");
    Serial.printf("[INIT] Broadcasting as: %s\n", DEVICE_NAME);
    Serial.printf("[INIT] Zone ID: %s\n", ZONE_ID);
    return true;
  }
  catch (const std::exception &e)
  {
    Serial.printf("[ERROR] BLE initialization failed: %s", e.what());
    return false;
  }
}

// ============================================================================
// GLOBAL STATE
// ============================================================================
// StatusLED statusLED(STATUS_LED_PIN);

void setup()
{
  Serial.begin(115200);
  delay(1000); // Allow serial to initialize

  Serial.println("\n========================================");
  Serial.println("  ESP32 BLE Zone Broadcaster v1.0");
  Serial.println("========================================\n");

  // Initialize status LED
  // statusLED.begin();
  // statusLED.setState(LED_OFF);
  delay(1000);

  // Initialize BLE
  if (!initBLE())
  {
    Serial.println("[ERROR] BLE initialization failed");
    // statusLED.setState(LED_FAULT);
    return;
  }

  // statusLED.setState(LED_ADVERTISING);

  Serial.println("\n[READY] Zone broadcaster is now active!\n");
}

void loop()
{
  // put your main code here, to run repeatedly:
  delay(2000);
  // statusLED.update();
}
