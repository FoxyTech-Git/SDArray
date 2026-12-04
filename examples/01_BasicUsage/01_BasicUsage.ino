/*
 * 01_BasicUsage — минимальный базовый пример работы с библиотекой SDArray.
 * Показывает создание виртуального массива на SD-карте, запись одного значения
 * по индексу и его последующее чтение без использования ОЗУ.
 */

#include <SPI.h>
#include <SD.h>
#include <SDArray.h>

#define CS_PIN 10

SDArray<int> numbers("basic.bin", 100);

void setup() {
  Serial.begin(9600);
  while (!Serial) { ; } // Ждём подключения USB-порта (актуально для плат с нативным USB)

  if (!SD.begin(CS_PIN)) {
    Serial.println(F("Ошибка инициализации SD!")); // Макрос F() хранит строку во Flash-памяти вместо ОЗУ
    return;
  }

  numbers[42] = 777;          // Запись числа 777 в 42-ю ячейку на SD-карте
  int value = numbers[42];    // Чтение числа обратно в переменную

  Serial.print(F("Значение в ячейке 42: "));
  Serial.println(value);
}

void loop() {}
