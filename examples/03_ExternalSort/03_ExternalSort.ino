/*
 * 03_ExternalSort — пример сортировки большого массива прямо на SD-карте.
 * Генерирует 100 случайных чисел и сортирует их по возрастанию алгоритмом выбора
 * (Selection Sort), минимизируя количество операций записи на флеш-память.
 */

#include <SPI.h>
#include <SD.h>
#include <SDArray.h>

#define CS_PIN 10
#define ARR_LEN 100

SDArray<int> arr("sort.bin", ARR_LEN);

void setup() {
  Serial.begin(9600);
  while (!Serial) { ; }

  if (!SD.begin(CS_PIN)) {
    Serial.println(F("Ошибка SD!"));
    return;
  }

  arr.remove();
  randomSeed(analogRead(A0)); // Инициализация генератора случайных чисел шумом с аналогового пина

  arr.beginBatch(); // Открываем файл один раз для ускорения массовых операций
  for (uint32_t i = 0; i < ARR_LEN; i++) {
    arr[i] = random(0, 1000);
  }

  Serial.println(F("Первые 10 элементов до сортировки:"));
  for (uint8_t i = 0; i < 10; i++) {
    Serial.print((int)arr[i]); // Явное приведение (int) нужно для выбора перегрузки Serial.print
    Serial.print(' ');
  }

  // Сортировка выбором (минимум перезаписей на карту)
  for (uint32_t i = 0; i < ARR_LEN - 1; i++) {
    uint32_t minIdx = i;
    int minVal = arr[i];

    for (uint32_t j = i + 1; j < ARR_LEN; j++) {
      int cur = arr[j];
      if (cur < minVal) {
        minVal = cur;
        minIdx = j;
      }
    }

    if (minIdx != i) {
      int temp = arr[i];
      arr[i] = minVal;
      arr[minIdx] = temp;
    }
  }

  Serial.println(F("\nПосле сортировки:"));
  for (uint8_t i = 0; i < 10; i++) {
    Serial.print((int)arr[i]);
    Serial.print(' ');
  }
  arr.endBatch();
}

void loop() {}
