/*
 * 01_BasicUsage — Minimal example demonstrating single-element write and read
 * on an SD card using standard [] subscript syntax without consuming RAM.
 */

#include <SPI.h>
#include <SD.h>
#include <SDArray.h>

#define CS_PIN 10

// Create a virtual array of 1000 integers stored in "basic.bin"
SDArray<int> arr("basic.bin", 1000);

void setup() {
  Serial.begin(9600);
  while (!Serial) { ; } // Wait for native USB serial port connection (Leonardo, Micro, ESP32-S2/S3)

  if (!SD.begin(CS_PIN)) {
    Serial.println(F("SD card initialization failed!")); // F() macro stores string literals in Flash instead of RAM
    return;
  }

  // Write a value directly to index 42
  arr[42] = 12345;

  // Read the value back into a standard variable
  int value = arr[42];

  Serial.print(F("Value at index 42: "));
  Serial.println(value);
}

void loop() {}
