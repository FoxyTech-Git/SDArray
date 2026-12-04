/*
 * 02_DataLogger_RingBuffer — пример реализации кольцевого буфера для логгера.
 * Записывает структуры с показаниями датчика в массив фиксированного размера (10 записей).
 * При достижении конца массива запись автоматически начинается заново с индекса 0.
 */

#include <SPI.h>
#include <SD.h>
#include <SDArray.h>

#define CS_PIN 10
#define BUFFER_SIZE 10

struct SensorLog {
  uint32_t timeMs;
  int analogVal;
};

SDArray<SensorLog> ringLog("ring.bin", BUFFER_SIZE);

void setup() {
  Serial.begin(9600);
  while (!Serial) { ; }

  if (!SD.begin(CS_PIN)) {
    Serial.println(F("Ошибка SD!"));
    return;
  }

  ringLog.remove();

  Serial.println(F("Запись 15 показаний в кольцевой буфер на 10 ячеек..."));
  for (uint32_t i = 0; i < 15; i++) {
    uint32_t ringIndex = i % BUFFER_SIZE; // Остаток от деления (%) зацикливает индекс от 0 до BUFFER_SIZE - 1
    ringLog[ringIndex] = SensorLog{millis(), analogRead(A0)}; // Составной литерал: создание структуры на лету
    delay(50);
  }

  Serial.println(F("\nАктуальные данные в кольцевом буфере:"));
  for (uint32_t i = 0; i < BUFFER_SIZE; i++) {
    SensorLog item = ringLog[i];
    Serial.print(F("["));
    Serial.print(i);
    Serial.print(F("] Время: "));
    Serial.print(item.timeMs);
    Serial.print(F(" мс | Значение A0: "));
    Serial.println(item.analogVal);
  }
}

void loop() {}
