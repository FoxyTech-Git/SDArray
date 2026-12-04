/*
 * 05_FullDemo — Complete showcase of all SDArray methods and supported data types:
 * int, float, custom structs, subscript [] operator, batch mode, exists(), length(), and remove().
 */

#include <SPI.h>
#include <SD.h>
#include <SDArray.h>

#define CS_PIN 10

struct LogEntry {
  uint32_t timestamp;
  float temperature;
};

SDArray<int> intArr("ints.bin", 1500);
SDArray<float> floatArr("floats.bin", 500);
SDArray<LogEntry> logArr("logs.bin", 100);

void setup() {
  Serial.begin(9600);
  while (!Serial) { ; } // Wait for native USB serial port connection

  if (!SD.begin(CS_PIN)) {
    Serial.println(F("SD card initialization failed!")); // F() stores string in Flash instead of RAM
    return;
  }
  Serial.println(F("SD card ready.\n"));

  intArr.remove();
  floatArr.remove();
  logArr.remove();

  // --- 1. FAST LOOP FILLING ---
  Serial.println(F("Filling ints.bin..."));
  
  intArr.beginBatch(); // Open file once for the entire loop
  for (uint32_t i = 0; i < intArr.length(); i++) {
    intArr[i] = i * 10;
  }
  intArr.endBatch();   // Flush buffer and close file

  /* 
  // STANDARD SLOW METHOD (opens and closes the file on every iteration, ~25-30 sec):
  for (uint32_t i = 0; i < intArr.length(); i++) {
    intArr[i] = i * 10;
  }
  */
  
  Serial.println(F("Done!\n"));

  // --- 2. READING, UPDATING, AND COPYING ---
  Serial.print(F("intArr[1234] before update: "));
  Serial.println((int)intArr[1234]); // Explicit (int) cast required for Proxy object in Serial.println()

  intArr[1234] = 9999;
  intArr[1235] = intArr[1234];

  Serial.print(F("intArr[1234] after update: "));
  Serial.println((int)intArr[1234]);
  Serial.print(F("intArr[1235] after copy: "));
  Serial.println((int)intArr[1235]);

  // --- 3. WORKING WITH FLOAT ---
  floatArr[10] = 36.6;
  Serial.print(F("\nfloatArr[10]: "));
  Serial.println((float)floatArr[10]);

  // --- 4. WORKING WITH STRUCT ---
  logArr[5] = LogEntry{170000500, 22.8}; // Compound literal creates and passes struct inline
  LogEntry readRecord = logArr[5];
  Serial.print(F("\nlogArr[5] -> Time: "));
  Serial.print(readRecord.timestamp);
  Serial.print(F(", Temp: "));
  Serial.println(readRecord.temperature);

  // --- 5. REMOVING FILE ---
  Serial.println(F("\nRemoving temporary file floats.bin..."));
  if (floatArr.remove()) {
    Serial.println(F("File floats.bin successfully removed."));
  }
}

void loop() {}
