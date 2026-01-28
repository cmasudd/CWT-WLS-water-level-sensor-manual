/**************************************************************************************************
 * ESP32 + RS485 (Modbus RTU) - Water Level Sensor Reader
 *
 * Default sensor parameters:
 *  - 9600, N, 8, 1
 *  - Slave ID = 1
 *
 * Registers (Holding, FC=0x03):
 *  - 0x0000 (40001) Slave ID (uint16)
 *  - 0x0003 (40004) Decimal places (uint16)
 *  - 0x0004 (40005) Measuring value (int16)
 *  - 0x000B (40012) Data mode: 0=big-endian, 1=little-endian (uint16)
 *  - 0x0016 (40023) Measuring value Float32 (2 regs, float32)
 *
 * Wiring:
 *  ESP32 -> RS485 transceiver (MAX485, etc)
 *   TX -> DI
 *   RX -> RO
 *   DE+RE (tied) -> GPIO control
 *
 **************************************************************************************************/

#include <Arduino.h>
#include <ModbusMaster.h>
#include <SoftwareSerial.h>

// ----- RS485 PINS -----
static const int RS485_TX_PIN    = 26;  // ESP32 TX -> DI
static const int RS485_RX_PIN    = 27;  // ESP32 RX <- RO
static const int RS485_DE_RE_PIN = 14;  // DE/RE tied together

// ----- MODBUS -----
static const uint8_t SENSOR_SLAVE_ID = 0x01;

// Register addresses (hex)
static const uint16_t REG_DECIMAL_PLACES = 0x0003;
static const uint16_t REG_VALUE_INT16    = 0x0004;
static const uint16_t REG_DATA_MODE      = 0x000B;
static const uint16_t REG_VALUE_FLOAT32  = 0x0016;

// RS485 serial + Modbus master
SoftwareSerial rs485Serial(RS485_RX_PIN, RS485_TX_PIN);
ModbusMaster node;

// ----- STATUS FLAGS (global) -----
static bool rs485_ready        = false;
static bool modbus_ready       = false;
static bool config_loaded      = false;
static bool sensor_online      = false;

// Config values
static uint16_t decimal_places = 0;
static uint16_t data_mode      = 0;   // 0=big-endian, 1=little-endian

// Timing (non-blocking)
static const uint32_t CONFIG_RETRY_MS  = 3000;
static const uint32_t READ_INTERVAL_MS = 1000;

static uint32_t lastConfigTryMs = 0;
static uint32_t lastReadMs      = 0;

// Diagnostics
static uint8_t  last_mb_error   = 0x00;
static uint32_t ok_reads        = 0;
static uint32_t fail_reads      = 0;

// ----- Modbus callbacks -----
void preTransmission() {
  digitalWrite(RS485_DE_RE_PIN, HIGH);
  delayMicroseconds(200); // allow driver enable settle
}

void postTransmission() {
  delayMicroseconds(200); // allow last byte to shift out
  digitalWrite(RS485_DE_RE_PIN, LOW);
}

// ----- Helpers -----
static float decodeFloat32(uint16_t reg0, uint16_t reg1, bool littleEndianWords) {
  union {
    uint32_t u;
    float f;
  } conv;

  if (!littleEndianWords) {
    // big-endian word order: reg0 = high word, reg1 = low word
    conv.u = (uint32_t(reg0) << 16) | uint32_t(reg1);
  } else {
    // little-endian word order: reg1 = high word, reg0 = low word
    conv.u = (uint32_t(reg1) << 16) | uint32_t(reg0);
  }
  return conv.f;
}

static float scaleInt16(int16_t raw, uint16_t dp) {
  float denom = 1.0f;
  for (uint16_t i = 0; i < dp; i++) denom *= 10.0f;
  return float(raw) / denom;
}

static void printModbusError(uint8_t err) {
  Serial.print("Modbus error: 0x");
  Serial.print(err, HEX);

  if (err == node.ku8MBResponseTimedOut) {
    Serial.println(" (Timeout)");
    Serial.println(" - Check A/B wiring, termination/bias, sensor power, Slave ID, baud/parity.");
  } else if (err == node.ku8MBInvalidCRC) {
    Serial.println(" (Invalid CRC)");
    Serial.println(" - Possible noise or wiring issue.");
  } else {
    Serial.println(" (Other)");
  }
}

static bool readConfigOnce() {
  // Read decimal places
  uint8_t r1 = node.readHoldingRegisters(REG_DECIMAL_PLACES, 1);
  if (r1 != node.ku8MBSuccess) {
    last_mb_error = r1;
    return false;
  }
  decimal_places = node.getResponseBuffer(0);

  // Read data mode (endianness)
  uint8_t r2 = node.readHoldingRegisters(REG_DATA_MODE, 1);
  if (r2 != node.ku8MBSuccess) {
    last_mb_error = r2;
    return false;
  }
  data_mode = node.getResponseBuffer(0);

  return true;
}

static bool readValueInt16(float &scaledValue, int16_t &rawValue) {
  uint8_t r = node.readHoldingRegisters(REG_VALUE_INT16, 1);
  if (r != node.ku8MBSuccess) {
    last_mb_error = r;
    return false;
  }
  uint16_t rawU = node.getResponseBuffer(0);
  rawValue = int16_t(rawU);
  scaledValue = scaleInt16(rawValue, decimal_places);
  return true;
}

static bool readValueFloat32(float &value) {
  uint8_t r = node.readHoldingRegisters(REG_VALUE_FLOAT32, 2);
  if (r != node.ku8MBSuccess) {
    last_mb_error = r;
    return false;
  }
  uint16_t reg0 = node.getResponseBuffer(0);
  uint16_t reg1 = node.getResponseBuffer(1);

  bool littleEndianWords = (data_mode == 1);
  value = decodeFloat32(reg0, reg1, littleEndianWords);
  return true;
}

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("RS485 Modbus - Water Level Sensor Reader");

  pinMode(RS485_DE_RE_PIN, OUTPUT);
  digitalWrite(RS485_DE_RE_PIN, LOW); // receive by default

  rs485Serial.begin(9600); // default 9600,N,8,1
  rs485_ready = true;

  node.begin(SENSOR_SLAVE_ID, rs485Serial);
  node.preTransmission(preTransmission);
  node.postTransmission(postTransmission);
  modbus_ready = true;

  Serial.print("RS485 ready: ");  Serial.println(rs485_ready ? "YES" : "NO");
  Serial.print("Modbus ready: "); Serial.println(modbus_ready ? "YES" : "NO");
}

void loop() {
  const uint32_t now = millis();

  // ---- CONFIG RETRY (non-blocking) ----
  if (rs485_ready && modbus_ready && !config_loaded) {
    if (now - lastConfigTryMs >= CONFIG_RETRY_MS) {
      lastConfigTryMs = now;

      Serial.println("Reading sensor config (decimal places / data mode)...");
      if (readConfigOnce()) {
        config_loaded = true;
        sensor_online = true;

        Serial.println("Config OK:");
        Serial.print(" - Decimal places: ");
        Serial.println(decimal_places);

        Serial.print(" - Data mode: ");
        Serial.print(data_mode);
        Serial.println(data_mode == 0 ? " (big-endian)" : " (little-endian)");

      } else {
        sensor_online = false;
        fail_reads++;
        printModbusError(last_mb_error);
      }
    }
  }

  // ---- PERIODIC READ (non-blocking) ----
  if (rs485_ready && modbus_ready && config_loaded) {
    if (now - lastReadMs >= READ_INTERVAL_MS) {
      lastReadMs = now;

      Serial.println("---------------------------------");
      Serial.print("Slave ID: ");
      Serial.println(SENSOR_SLAVE_ID);

      // Read Int16 value
      float scaledInt16 = 0.0f;
      int16_t rawInt16 = 0;
      bool okInt = readValueInt16(scaledInt16, rawInt16);

      // Read Float32 value
      float valueF32 = 0.0f;
      bool okF32 = readValueFloat32(valueF32);

      if (okInt || okF32) {
        sensor_online = true;
        ok_reads++;

        if (okInt) {
          Serial.print("Int16 raw: ");
          Serial.print(rawInt16);
          Serial.print(" | scaled (dp=");
          Serial.print(decimal_places);
          Serial.print("): ");
          Serial.println(scaledInt16, (decimal_places > 6 ? 6 : decimal_places));
        } else {
          Serial.println("Int16 read: FAIL");
          printModbusError(last_mb_error);
        }

        if (okF32) {
          Serial.print("Float32 value: ");
          Serial.println(valueF32, 6);
        } else {
          Serial.println("Float32 read: FAIL");
          printModbusError(last_mb_error);
        }

      } else {
        sensor_online = false;
        fail_reads++;
        printModbusError(last_mb_error);
      }

      // Status summary
      Serial.print("Sensor online: ");
      Serial.println(sensor_online ? "YES" : "NO");
      Serial.print("OK reads: ");
      Serial.print(ok_reads);
      Serial.print(" | FAIL reads: ");
      Serial.println(fail_reads);
    }
  }

  // Optional: if something is not ready, report occasionally (no blocking)
  static uint32_t lastWarnMs = 0;
  if (now - lastWarnMs >= 5000) {
    lastWarnMs = now;
    if (!rs485_ready)  Serial.println("WARN: RS485 serial not ready.");
    if (!modbus_ready) Serial.println("WARN: Modbus not ready.");
    if (!config_loaded) Serial.println("INFO: Waiting config read...");
  }
}
