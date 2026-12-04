/*
 * 04_BinarySearch — Fast O(log N) binary search over a sorted 1500-element array
 * stored on an SD card. Finds any target value in at most 11 SD reads instead of scanning
 * all 1500 elements sequentially. Returns -1 if the target value is not found.
 */

#include <SPI.h>
#include <SD.h>
#include <SDArray.h>

#define CS_PIN 10
#define ARRAY_LEN 1500

SDArray<int> sortedArr("bsearch.bin", ARRAY_LEN);

// Signed int32_t is used so 'right' can safely go below 0 (-1) without unsigned underflow
int32_t binarySearchSD(int target) {
  int32_t left = 0;
  int32_t right = (int32_t)sortedArr.length() - 1;

  sortedArr.beginBatch(); // Keep file open during search steps
  while (left <= right) {
    int32_t mid = left + (right - left) / 2;
    int midVal = sortedArr[mid];

    if (midVal == target) {
      sortedArr.endBatch();
      return mid;
    }
    if (midVal < target) {
      left = mid + 1;
    } else {
      right = mid - 1;
    }
  }
  sortedArr.endBatch();
  return -1; // Target not found
}

void setup() {
  Serial.begin(9600);
  while (!Serial) { ; }

  if (!SD.begin(CS_PIN)) {
    Serial.println(F("SD card initialization failed!"));
    return;
  }

  sortedArr.remove();

  // Populate sorted array with multiples of 5: 0, 5, 10, 15 ... 7495
  Serial.println(F("Generating sorted array..."));
  sortedArr.beginBatch();
  for (uint32_t i = 0; i < ARRAY_LEN; i++) {
    sortedArr[i] = i * 5;
  }
  sortedArr.endBatch();

  // Case 1: Search for an existing value (6170 -> index 1234)
  int target1 = 6170;
  Serial.print(F("Searching for "));
  Serial.print(target1);
  Serial.print(F(" -> Index: "));
  Serial.println(binarySearchSD(target1));

  // Case 2: Search for a missing value between steps (6172 is not divisible by 5 -> returns -1)
  int target2 = 6172;
  Serial.print(F("Searching for "));
  Serial.print(target2);
  Serial.print(F(" (not in array) -> Index: "));
  Serial.println(binarySearchSD(target2));

  // Case 3: Search for a value out of upper bounds (9999 > 7495 -> returns -1)
  int target3 = 9999;
  Serial.print(F("Searching for "));
  Serial.print(target3);
  Serial.print(F(" (out of bounds) -> Index: "));
  Serial.println(binarySearchSD(target3));
}

void loop() {}
