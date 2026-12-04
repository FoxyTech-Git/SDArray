/*
 * SDArray.h — шаблонная библиотека для хранения больших массивов на SD-карте.
 * Позволяет работать с массивами любых типов (int, float, struct) через оператор [],
 * практически не расходуя оперативную память (RAM) микроконтроллера.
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

    class Proxy {
      private:
        SDArray<T>& _arr;
        uint32_t _index;

      public:
        Proxy(SDArray<T>& arr, uint32_t index) : _arr(arr), _index(index) {}

        Proxy& operator=(T val) {
          _arr.write(_index, val);
          return *this;
        }

        Proxy& operator=(const Proxy& other) {
          _arr.write(_index, (T)other);
          return *this;
        }

        operator T() const {
          return _arr.read(_index);
        }
    };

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

    Proxy operator[](uint32_t index) {
      return Proxy(*this, index);
    }

    bool beginBatch() {
      if (!SD.exists(_filename)) {
        File f = SD.open(_filename, FILE_WRITE);
        if (!f) return false;
        f.close();
      }
      _batchFile = SD.open(_filename, O_READ | O_WRITE);
      if (_batchFile) {
        _isBatch = true;
        return true;
      }
      return false;
    }

    void endBatch() {
      if (_isBatch) {
        _batchFile.close();
        _isBatch = false;
      }
    }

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

    uint32_t length() {
      return _size;
    }

    bool exists() {
      return SD.exists(_filename);
    }

    bool remove() {
      return SD.remove(_filename);
    }
};

#endif
