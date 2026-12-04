/*
 * SDArray.h — Template-based Arduino library for storing virtual arrays on an SD card.
 * Allows reading, writing, and indexing large arrays of any data type (int, float, struct)
 * directly on the SD card with minimal RAM usage via standard [] operator overloading.
 */

#ifndef SDARRAY_H
#define SDARRAY_H

#include <Arduino.h>
#include <SD.h>

template <typename T>
class SDArray {
  private:
    const char* _filename;
    uint32_t _size;
    File _batchFile;
    bool _isBatch = false;

    // Helper proxy class to distinguish between reading (T x = arr[i]) and writing (arr[i] = x)
    class Proxy {
      private:
        SDArray<T>& _arr;
        uint32_t _index;

      public:
        Proxy(SDArray<T>& arr, uint32_t index) : _arr(arr), _index(index) {}

        // Triggered on assignment: arr[i] = val;
        Proxy& operator=(T val) {
          _arr.write(_index, val);
          return *this;
        }

        // Triggered on copying between cells: arr[i] = arr[j];
        Proxy& operator=(const Proxy& other) {
          _arr.write(_index, (T)other);
          return *this;
        }

        // Triggered on reading: T x = arr[i];
        operator T() const {
          return _arr.read(_index);
        }
    };

    // Expands the file with zero bytes if targetPos is beyond the current end of file
    void _ensureSpace(File& file, uint32_t targetPos) {
      uint32_t currentSize = file.size();
      if (targetPos > currentSize) {
        file.seek(currentSize);
        uint32_t missing = targetPos - currentSize;
        for (uint32_t i = 0; i < missing; i++) {
          file.write((uint8_t)0);
        }
      }
    }

  public:
    SDArray(const char* filename, uint32_t size) : _filename(filename), _size(size) {}

    // Subscript operator [] overloading
    Proxy operator[](uint32_t index) {
      return Proxy(*this, index);
    }

    // Opens the file in persistent read/write mode for fast bulk operations inside loops
    bool beginBatch() {
      if (!SD.exists(_filename)) {
        File f = SD.open(_filename, FILE_WRITE);
        if (!f) return false;
        f.close();
      }
      // Open with O_READ | O_WRITE (excluding O_APPEND so seek() works properly on AVR)
      _batchFile = SD.open(_filename, O_READ | O_WRITE);
      if (_batchFile) {
        _isBatch = true;
        return true;
      }
      return false;
    }

    // Flushes data to the SD card and closes the batch file
    void endBatch() {
      if (_isBatch) {
        _batchFile.close();
        _isBatch = false;
      }
    }

    // Reads a single element at the given index
    T read(uint32_t index) {
      T val = T();
      if (index >= _size) return val;

      if (_isBatch) {
        if (_batchFile.seek(index * sizeof(T))) {
          _batchFile.read((uint8_t*)&val, sizeof(T));
        }
        return val;
      }

      File file = SD.open(_filename, FILE_READ);
      if (!file) return val;

      if (file.seek(index * sizeof(T))) {
        file.read((uint8_t*)&val, sizeof(T));
      }
      file.close();
      return val;
    }

    // Writes or updates a single element at the given index
    bool write(uint32_t index, T val) {
      if (index >= _size) return false;
      uint32_t pos = index * sizeof(T);

      if (_isBatch) {
        _ensureSpace(_batchFile, pos);
        _batchFile.seek(pos);
        _batchFile.write((const uint8_t*)&val, sizeof(T));
        return true;
      }

      if (!SD.exists(_filename)) {
        File f = SD.open(_filename, FILE_WRITE);
        if (!f) return false;
        f.close();
      }

      File file = SD.open(_filename, O_READ | O_WRITE);
      if (!file) return false;

      _ensureSpace(file, pos);
      file.seek(pos);
      file.write((const uint8_t*)&val, sizeof(T));
      file.close();
      return true;
    }

    // Returns the configured array length
    uint32_t length() {
      return _size;
    }

    // Checks if the backing file exists on the SD card
    bool exists() {
      return SD.exists(_filename);
    }

    // Deletes the backing file from the SD card
    bool remove() {
      return SD.remove(_filename);
    }
};

#endif
