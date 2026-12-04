**English** | [Русский](README_RU.md)

# SDArray

A lightweight template-based Arduino library that allows you to create and use large arrays of any data type (`int`, `float`, `long`, `struct`) directly on an **SD card**, using virtually no microcontroller RAM.

## Features
* **RAM Saving:** Only the filename and array size (~10 bytes) are stored in RAM instead of thousands of bytes of data.
* **Familiar Syntax:** Supports `[]` operator overloading for reading, updating, and copying elements (`arr[10] = 500;`).
* **Any Data Type:** Works with `int`, `float`, `uint32_t`, and custom `struct` types.
* **Fast Batch Mode:** `beginBatch()` and `endBatch()` methods speed up bulk read/write operations inside loops by dozens of times.
* **Automatic File Expansion:** Allows writing data to any arbitrary index even on an empty or newly created file.

## Installation
1. Search for **`SDArray`** in the **Arduino Library Manager** and click **Install**.
2. Alternatively, download the repository as a `.zip` archive and go to **Sketch -> Include Library -> Add .ZIP Library...** in Arduino IDE.

## Quick Start

```cpp
#include <SPI.h>
#include <SD.h>
#include <SDArray.h>

// Create a virtual array of 1500 int elements on the SD card
SDArray<int> myArr("data.bin", 1500);

void setup() {
  Serial.begin(9600);
  SD.begin(10);

  // Fast bulk filling in a loop
  myArr.beginBatch();
  for (uint32_t i = 0; i < myArr.length(); i++) {
    myArr[i] = i * 10;
  }
  myArr.endBatch();

  // Single-element update and read
  myArr[1234] = 9999;
  int val = myArr[1234];
  Serial.println(val); // Prints 9999
}

void loop() {}
```

## API Reference

* `SDArray<T>(const char* filename, uint32_t size)` — Constructor. Sets the filename (8.3 format for AVR) and maximum number of elements.
* `arr[index]` — Reads or writes an element at the given index. When passing directly to `Serial.println()`, an explicit type cast is required: `Serial.println((int)arr[0]);`.
* `T read(uint32_t index)` — Explicitly reads an element at the given index.
* `bool write(uint32_t index, T val)` — Explicitly writes an element at the given index.
* `bool beginBatch()` — Keeps the file open for fast bulk read/write operations inside loops.
* `void endBatch()` — Flushes data and closes the file after batch operations.
* `uint32_t length()` — Returns the configured array size.
* `bool exists()` — Checks if the array file exists on the SD card.
* `bool remove()` — Deletes the array file from the SD card.

## Examples & Tools

* **`01_BasicUsage`** — Minimal example showing how to write and read a single value.
* **`02_DataLogger_RingBuffer`** — Ring buffer implementation for continuous sensor data logging without overflowing the SD card.
* **`03_ExternalSort`** — In-place Selection Sort of an array directly on the SD card without using RAM.
* **`04_BinarySearch`** — Fast binary search (`O(log N)`) over a sorted array stored on the SD card.
* **`05_FullDemo`** — Complete demonstration of all library methods, data types (`int`, `float`, `struct`), and batch mode.
* **`SD_CLI_Tool`** *(Auxiliary Tool)* — Standalone interactive command-line utility for debugging and managing SD card files via Serial (`ls`, `cd`, `pwd`, `cat`, `hexdump`, `readbin`, `cp`, `mv`, `rm`, `mkdir`, `rmdir`, etc.). Note: This is an independent debugging tool, not an example of `SDArray` usage.

## Important Notes
1. **Filenames:** When using the standard `SD.h` library on AVR boards (Uno, Nano, Mega), use short **8.3 filenames** (up to 8 characters before the dot and 3 after, e.g., `ints.bin`).
2. **Single vs. Batch Operations:** Single access (`arr[i] = x`) automatically opens and closes the file on each call. Inside large loops, always wrap operations in `beginBatch()` and `endBatch()`, otherwise execution will take tens of seconds.

## License
This project is licensed under the MIT License — see the [LICENSE](LICENSE) file for details.
