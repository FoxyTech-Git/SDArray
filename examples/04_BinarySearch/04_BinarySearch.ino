/*
 * 04_BinarySearch — пример быстрого бинарного поиска (O(log N)) по массиву на SD-карте.
 * Заполняет отсортированный массив на 1500 элементов и находит нужные значения
 * максимум за 11 чтений с карты вместо полного перебора. Также демонстрирует возврат -1,
 * если искомое значение отсутствует в массиве.
 */

#include <SPI.h>
#include <SD.h>
#include <SDArray.h>

#define CS_PIN 10
#define ARR_LEN 1500

SDArray<int> sortedArr("search.bin", ARR_LEN);

// Функция бинарного поиска: возвращает индекс элемента или -1, если элемент не найден
int32_t binarySearchSD(int target) { // Используем знаковый int32_t, чтобы иметь возможность вернуть -1
  int32_t left = 0;
  int32_t right = sortedArr.length() - 1;

  while (left <= right) {
    int32_t mid = left + (right - left) / 2; // Защита от переполнения при сложении границ
    int midVal = sortedArr[mid];

    if (midVal == target) {
      return mid; // Элемент найден
    } else if (midVal < target) {
      left = mid + 1;
    } else {
      right = mid - 1;
    }
  }
  return -1; // Элемент отсутствует в массиве
}

void setup() {
  Serial.begin(9600);
  while (!Serial) { ; }

  if (!SD.begin(CS_PIN)) {
    Serial.println(F("Ошибка SD!"));
    return;
  }

  sortedArr.remove();

  Serial.println(F("Заполняем отсортированный массив на 1500 элементов..."));
  sortedArr.beginBatch();
  for (uint32_t i = 0; i < ARR_LEN; i++) {
    sortedArr[i] = i * 5; // Записываем числа кратные 5: 0, 5, 10, 15 ... 7495
  }

  // 1. Поиск существующего числа (6170 = 1234 * 5)
  int target1 = 6170;
  int32_t foundIndex1 = binarySearchSD(target1);
  Serial.print(F("Поиск числа "));
  Serial.print(target1);
  Serial.print(F(" -> Индекс: "));
  Serial.println(foundIndex1); // Выведет 1234

  // 2. Поиск числа внутри диапазона, которого нет в массиве (не кратно 5 -> вернёт -1)
  int target2 = 6172;
  int32_t foundIndex2 = binarySearchSD(target2);
  Serial.print(F("Поиск числа "));
  Serial.print(target2);
  Serial.print(F(" (отсутствует) -> Индекс: "));
  Serial.println(foundIndex2); // Гарантированно выведет -1

  // 3. Поиск числа за пределами верхней границы массива (максимум 7495 -> вернёт -1)
  int target3 = 9999;
  int32_t foundIndex3 = binarySearchSD(target3);
  Serial.print(F("Поиск числа "));
  Serial.print(target3);
  Serial.print(F(" (вне диапазона) -> Индекс: "));
  Serial.println(foundIndex3); // Гарантированно выведет -1

  sortedArr.endBatch();
}

void loop() {}
