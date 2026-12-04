/*
 * 02_DataLogger_RingBuffer — Continuous sensor data logger using a fixed-size ring buffer
 * on an SD card. When the buffer reaches the end, it wraps around using the modulo (%) operator
 * and overwrites the oldest entries without overflowing the SD card.
 */

#include <SPI.h>
#include <SD.h>
#include <SDArray.h>

#define CS_PIN 10
#define MAX_RECORDS 50

struct SensorRecord {
  uint32_t timeMs;
  int sensorValue;
};

SDArray<SensorRecord> ringLog("ringlog.bin", MAX_RECORDS);
uint32_t writeIndex = 0;

void setup() {
  Serial.begin(9600);
  while (!Serial) { ; } // Wait for native USB serial port connection

  if (!SD.begin(CS_PIN)) {
    Serial.println(F("SD card initialization failed!")); // F() stores string in Flash memory
    return;
  }

  ringLog.remove(); // Start with a clean log file
  Serial.println(F("Ring buffer logger started..."));
}

void loop() {
  // Simulate reading an analog sensor on pin A0
  int reading = analogRead(A0);

  // Modulo (%) wraps writeIndex back to 0 once it reaches MAX_RECORDS
  uint32_t slot = writeIndex % MAX_RECORDS;

  // Compound literal creates and passes the struct directly without a temporary variable
  ringLog[slot] = SensorRecord{millis(), reading};

  // Read back the stored record to verify
  SensorRecord saved = ringLog[slot];
  Serial.print(F("Slot ["));
  Serial.print(slot);
  Serial.print(F("] -> Time: "));
  Serial.print(saved.timeMs);
  Serial.print(F(" ms, Value: "));
  Serial.println(saved.sensorValue);

  writeIndex++;
  delay(1000);
}
