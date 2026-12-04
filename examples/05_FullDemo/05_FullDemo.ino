/*
 * 05_FullDemo — полная демонстрация всех возможностей библиотеки SDArray.
 * Показывает работу пакетного режима (beginBatch/endBatch), одиночного чтения/записи,
 * копирования элементов, работы с типами int, float, пользовательскими структурами (struct)
 * и удаления файлов с SD-карты.
 */

#include <SPI.h>
#include <SD.h>
#include <SDArray.h>

#define CS_PIN 10

struct LogEntry {
  uint32_t timestamp;
  float temperature;
};

SDArray<int> intArr("ints.bin", 1500);
SDArray<float> floatArr("floats.bin", 500);
SDArray<LogEntry> logArr("logs.bin", 100);

void setup() {
  Serial.begin(9600);
  while (!Serial) { ; } // Ждём подключения USB-порта (актуально для плат с нативным USB: Leonardo, Micro, ESP32-S2/S3)

  if (!SD.begin(CS_PIN)) {
    Serial.println(F("Ошибка инициализации SD!")); // Макрос F() хранит строку во Flash-памяти вместо ОЗУ
    return;
  }
  Serial.println(F("SD-карта готова.\n"));

  intArr.remove();
  floatArr.remove();
  logArr.remove();

  // --- 1. ЗАПОЛНЕНИЕ В ЦИКЛЕ ---
  Serial.println(F("Заполняем ints.bin..."));
  
  intArr.beginBatch(); // Открываем файл 1 раз на весь цикл для ускорения записи
  for (uint32_t i = 0; i < intArr.length(); i++) {
    intArr[i] = i * 10;
  }
  intArr.endBatch();   // Сбрасываем буфер на карту и закрываем файл

  /* 
  // СТАНДАРТНЫЙ ДОЛГИЙ СПОСОБ (файл открывается и закрывается на каждой итерации, ~25-30 сек):
  for (uint32_t i = 0; i < intArr.length(); i++) {
    intArr[i] = i * 10;
  }
  */
  
  Serial.println(F("Готово!\n"));

  // --- 2. ЧТЕНИЕ, ПЕРЕЗАПИСЬ И КОПИРОВАНИЕ ---
  Serial.print(F("intArr[1234] до изменения: "));
  Serial.println((int)intArr[1234]); // Явное приведение (int), так как Serial.println не знает, какой тип выбрать для Proxy-объекта

  intArr[1234] = 9999;
  intArr[1235] = intArr[1234];

  Serial.print(F("intArr[1234] после изменения: "));
  Serial.println((int)intArr[1234]);
  Serial.print(F("intArr[1235] после копирования: "));
  Serial.println((int)intArr[1235]);

  // --- 3. РАБОТА С FLOAT ---
  floatArr[10] = 36.6;
  Serial.print(F("\nfloatArr[10]: "));
  Serial.println((float)floatArr[10]);

  // --- 4. РАБОТА СО СТРУКТУРОЙ ---
  logArr[5] = LogEntry{170000500, 22.8}; // Составной литерал: создаём и передаём структуру на лету без объявления переменной
  LogEntry readRecord = logArr[5];
  Serial.print(F("\nlogArr[5] -> Время: "));
  Serial.print(readRecord.timestamp);
  Serial.print(F(", Температура: "));
  Serial.println(readRecord.temperature);

  // --- 5. УДАЛЕНИЕ ---
  Serial.println(F("\nУдаляем временный файл floats.bin..."));
  if (floatArr.remove()) {
    Serial.println(F("Файл floats.bin успешно удален."));
  }
}

void loop() {}
