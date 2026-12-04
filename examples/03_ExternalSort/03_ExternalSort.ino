/*
 * 03_ExternalSort — In-place Selection Sort performed directly on a large array
 * stored on an SD card. Uses beginBatch()/endBatch() to minimize SD wear and execution time
 * while keeping RAM usage near zero.
 */

#include <SPI.h>
#include <SD.h>
#include <SDArray.h>

#define CS_PIN 10
#define ARRAY_LEN 100

SDArray<int> dataArr("sort.bin", ARRAY_LEN);

void setup() {
  Serial.begin(9600);
  while (!Serial) { ; } // Wait for native USB serial port connection

  if (!SD.begin(CS_PIN)) {
    Serial.println(F("SD card initialization failed!"));
    return;
  }

  dataArr.remove();
  randomSeed(analogRead(A0)); // Seed pseudo-random generator with floating analog pin noise

  // Open file once for fast batch operations
  dataArr.beginBatch();

  // 1. Fill array with random numbers
  Serial.println(F("Before sorting (first 10):"));
  for (uint32_t i = 0; i < ARRAY_LEN; i++) {
    dataArr[i] = random(0, 1000);
    if (i < 10) {
      Serial.print((int)dataArr[i]); // Explicit (int) cast required for Proxy object in Serial.print()
      Serial.print(' ');
    }
  }
  Serial.println();

  // 2. Selection Sort (chosen for minimal write cycles on Flash/SD memory)
  for (uint32_t i = 0; i < ARRAY_LEN - 1; i++) {
    uint32_t minIdx = i;
    int minVal = dataArr[i];

    for (uint32_t j = i + 1; j < ARRAY_LEN; j++) {
      int current = dataArr[j];
      if (current < minVal) {
        minVal = current;
        minIdx = j;
      }
    }

    if (minIdx != i) {
      int temp = dataArr[i];
      dataArr[i] = minVal;
      dataArr[minIdx] = temp;
    }
  }

  Serial.println(F("\nAfter sorting (first 10):"));
  for (uint32_t i = 0; i < 10; i++) {
    Serial.print((int)dataArr[i]);
    Serial.print(' ');
  }
  Serial.println();

  dataArr.endBatch(); // Flush and close the file
}

void loop() {}
