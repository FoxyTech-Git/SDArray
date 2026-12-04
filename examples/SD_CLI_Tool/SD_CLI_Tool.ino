/*
 * SD_CLI_Tool — интерактивная утилита командной строки (CLI) для работы с SD-картой через Serial.
 * 
 * ВАЖНО: Этот файл не является примером использования библиотеки SDArray.
 * Это самостоятельный вспомогательный инструмент для отладки, навигации по SD-карте,
 * просмотра текстовых и бинарных файлов (включая файлы, созданные через SDArray).
 */

#include <SPI.h>
#include <SD.h>

#define CS 10
const size_t BUFFER_SIZE = 96;
const size_t PATH_SIZE = 48;
const unsigned long INPUT_TIMEOUT_MS = 250; // Автозавершение ввода через 250 мс

char inputBuffer[BUFFER_SIZE];
size_t bufferIndex = 0;
unsigned long lastCharTime = 0;
bool ignoreNextNewline = false;
char currentDir[PATH_SIZE] = "/";

// Общие рабочие буферы путей для экономии ОЗУ на AVR
char pathBuf1[PATH_SIZE];
char pathBuf2[PATH_SIZE];

void resolvePath(const char* input, char* outPath, size_t maxLen) {
  if (!input || strlen(input) == 0) {
    strncpy(outPath, currentDir, maxLen - 1);
    outPath[maxLen - 1] = '\0';
    return;
  }

  if (input[0] == '/') {
    strncpy(outPath, input, maxLen - 1);
    outPath[maxLen - 1] = '\0';
  } else {
    strncpy(outPath, currentDir, maxLen - 1);
    outPath[maxLen - 1] = '\0';
    if (strcmp(outPath, "/") != 0 && strlen(outPath) < maxLen - 1) {
      strcat(outPath, "/");
    }
    strncat(outPath, input, maxLen - strlen(outPath) - 1);
  }

  size_t len = strlen(outPath);
  if (len > 1 && outPath[len - 1] == '/') {
    outPath[len - 1] = '\0';
  }
}

void printPrompt() {
  Serial.print(F("sd-cli:"));
  Serial.print(currentDir);
  Serial.print(F("> "));
}

void printHelp() {
  Serial.println(F("\n--- Доступные команды CLI ---"));
  Serial.println(F("help                  - Список команд"));
  Serial.println(F("clear                 - Очистить экран (PuTTY/VS Code)"));
  Serial.println(F("pwd                   - Текущая директория"));
  Serial.println(F("cd <путь>             - Сменить директорию (.. или /)"));
  Serial.println(F("ls [путь]             - Список файлов и папок"));
  Serial.println(F("cat <файл>            - Вывести файл как текст"));
  Serial.println(F("hexdump <файл>        - Шестнадцатеричный дамп файла"));
  Serial.println(F("readbin <файл> [тип]  - Бинарный массив [int|float]"));
  Serial.println(F("write <файл> <текст>  - Дозаписать строку в файл"));
  Serial.println(F("touch <файл>          - Создать пустой файл"));
  Serial.println(F("cp <откуда> <куда>    - Копировать файл"));
  Serial.println(F("mv <откуда> <куда>    - Переместить / переименовать файл"));
  Serial.println(F("mkdir <путь>          - Создать каталог"));
  Serial.println(F("rmdir <путь>          - Рекурсивно удалить каталог"));
  Serial.println(F("rm <файл>             - Удалить файл"));
  Serial.println(F("exists <путь>         - Проверить наличие объекта"));
  Serial.println(F("size <путь>           - Размер файла в байтах"));
  Serial.println(F("-----------------------------"));
}

void listDirectory(File dir, uint8_t numTabs) {
  while (true) {
    File entry = dir.openNextFile();
    if (!entry) break;

    for (uint8_t i = 0; i < numTabs; i++) {
      Serial.print(F("  "));
    }
    Serial.print(entry.name());
    if (entry.isDirectory()) {
      Serial.println(F("/"));
      listDirectory(entry, numTabs + 1);
    } else {
      Serial.print(F("\t\t"));
      Serial.print(entry.size(), DEC);
      Serial.println(F(" bytes"));
    }
    entry.close();
  }
}

void cmdCd(char* arg) {
  if (strlen(arg) == 0 || strcmp(arg, "/") == 0) {
    strcpy(currentDir, "/");
    return;
  }

  if (strcmp(arg, "..") == 0) {
    char* lastSlash = strrchr(currentDir, '/');
    if (lastSlash && lastSlash != currentDir) {
      *lastSlash = '\0';
    } else {
      strcpy(currentDir, "/");
    }
    return;
  }

  resolvePath(arg, pathBuf1, PATH_SIZE);

  File dir = SD.open(pathBuf1);
  if (!dir) {
    Serial.println(F("Ошибка: директория не найдена."));
    return;
  }
  if (!dir.isDirectory()) {
    Serial.println(F("Ошибка: путь не является директорией."));
    dir.close();
    return;
  }
  dir.close();
  strncpy(currentDir, pathBuf1, PATH_SIZE - 1);
  currentDir[PATH_SIZE - 1] = '\0';
}

void cmdLs(char* arg) {
  resolvePath(arg, pathBuf1, PATH_SIZE);

  File dir = SD.open(pathBuf1);
  if (!dir) {
    Serial.print(F("Ошибка: не удалось открыть "));
    Serial.println(pathBuf1);
    return;
  }
  if (!dir.isDirectory()) {
    Serial.println(F("Ошибка: путь не является каталогом."));
    dir.close();
    return;
  }
  Serial.print(F("Содержимое "));
  Serial.println(pathBuf1);
  listDirectory(dir, 0);
  dir.close();
}

void cmdCat(char* arg) {
  if (strlen(arg) == 0) {
    Serial.println(F("Использование: cat <файл>"));
    return;
  }
  resolvePath(arg, pathBuf1, PATH_SIZE);

  File myFile = SD.open(pathBuf1, FILE_READ);
  if (!myFile) {
    Serial.println(F("Ошибка: не удалось открыть файл."));
    return;
  }
  Serial.println(F("--- НАЧАЛО ФАЙЛА ---"));
  while (myFile.available()) {
    Serial.write(myFile.read());
  }
  Serial.println(F("\n--- КОНЕЦ ФАЙЛА ---"));
  myFile.close();
}

void cmdHexdump(char* arg) {
  if (strlen(arg) == 0) {
    Serial.println(F("Использование: hexdump <файл>"));
    return;
  }
  resolvePath(arg, pathBuf1, PATH_SIZE);

  File myFile = SD.open(pathBuf1, FILE_READ);
  if (!myFile) {
    Serial.println(F("Ошибка: не удалось открыть файл."));
    return;
  }

  uint32_t offset = 0;
  uint8_t buf[16];

  while (myFile.available()) {
    int bytesRead = myFile.read(buf, 16);

    char addrStr[11];
    snprintf(addrStr, sizeof(addrStr), "%08lX: ", offset);
    Serial.print(addrStr);

    for (int i = 0; i < 16; i++) {
      if (i < bytesRead) {
        if (buf[i] < 0x10) Serial.print('0');
        Serial.print(buf[i], HEX);
        Serial.print(' ');
      } else {
        Serial.print(F("   "));
      }
      if (i == 7) Serial.print(' ');
    }

    Serial.print(F(" |"));
    for (int i = 0; i < bytesRead; i++) {
      char c = (buf[i] >= 32 && buf[i] <= 126) ? (char)buf[i] : '.';
      Serial.print(c);
    }
    Serial.println('|');

    offset += bytesRead;
  }
  myFile.close();
}

void cmdReadBin(char* args) {
  char* rawPath = strtok(args, " ");
  char* type = strtok(NULL, " ");

  if (!rawPath) {
    Serial.println(F("Использование: readbin <файл> [int|float]"));
    return;
  }

  bool isFloat = (type && strcmp(type, "float") == 0);
  size_t elemSize = isFloat ? sizeof(float) : sizeof(int);

  resolvePath(rawPath, pathBuf1, PATH_SIZE);

  File myFile = SD.open(pathBuf1, FILE_READ);
  if (!myFile) {
    Serial.println(F("Ошибка: не удалось открыть файл."));
    return;
  }

  uint32_t idx = 0;
  while (myFile.available() >= (int)elemSize) {
    Serial.print('[');
    Serial.print(idx++);
    Serial.print(F("] = "));
    if (isFloat) {
      float val = 0;
      myFile.read((uint8_t*)&val, sizeof(float));
      Serial.println(val);
    } else {
      int val = 0;
      myFile.read((uint8_t*)&val, sizeof(int));
      Serial.println(val);
    }
  }
  myFile.close();
}

void cmdWrite(char* args) {
  char* rawPath = strtok(args, " ");
  char* content = strtok(NULL, "");

  if (!rawPath || !content) {
    Serial.println(F("Использование: write <файл> <текст>"));
    return;
  }

  resolvePath(rawPath, pathBuf1, PATH_SIZE);

  File myFile = SD.open(pathBuf1, FILE_WRITE);
  if (!myFile) {
    Serial.println(F("Ошибка: не удалось открыть файл."));
    return;
  }
  myFile.println(content);
  myFile.close();
  Serial.println(F("Строка добавлена."));
}

void cmdTouch(char* arg) {
  if (strlen(arg) == 0) {
    Serial.println(F("Использование: touch <файл>"));
    return;
  }
  resolvePath(arg, pathBuf1, PATH_SIZE);

  if (SD.exists(pathBuf1)) {
    Serial.println(F("Файл уже существует."));
    return;
  }
  File myFile = SD.open(pathBuf1, FILE_WRITE);
  if (myFile) {
    myFile.close();
    Serial.println(F("Файл создан."));
  } else {
    Serial.println(F("Ошибка создания файла."));
  }
}

// Безопасное копирование с поочерёдным открытием файлов и контролем точного размера
bool copyFileInternal(const char* srcPath, char* dstPath) {
  if (strcmp(srcPath, dstPath) == 0) return false;

  File f = SD.open(srcPath, FILE_READ);
  if (!f || f.isDirectory()) {
    if (f) f.close();
    return false;
  }
  uint32_t totalSize = f.size();
  f.close();

  if (SD.exists(dstPath)) {
    File checkDst = SD.open(dstPath, FILE_READ);
    if (checkDst) {
      bool isDir = checkDst.isDirectory();
      checkDst.close();
      if (isDir) {
        const char* baseName = strrchr(srcPath, '/');
        baseName = baseName ? baseName + 1 : srcPath;
        if (strcmp(dstPath, "/") != 0 && strlen(dstPath) < PATH_SIZE - 1) {
          strcat(dstPath, "/");
        }
        strncat(dstPath, baseName, PATH_SIZE - strlen(dstPath) - 1);
      }
    }
  }

  if (strcmp(srcPath, dstPath) == 0) return false;

  if (SD.exists(dstPath)) {
    SD.remove(dstPath);
  }

  f = SD.open(dstPath, FILE_WRITE);
  if (!f) return false;
  f.close();

  uint32_t copied = 0;
  uint8_t buf[32];

  while (copied < totalSize) {
    size_t toRead = (totalSize - copied > sizeof(buf)) ? sizeof(buf) : (size_t)(totalSize - copied);

    f = SD.open(srcPath, FILE_READ);
    if (!f) return false;
    f.seek(copied);
    int bytesRead = f.read(buf, toRead);
    f.close();

    if (bytesRead <= 0) return false;

    f = SD.open(dstPath, FILE_WRITE);
    if (!f) return false;
    size_t bytesWritten = f.write(buf, bytesRead);
    f.close();

    if (bytesWritten != (size_t)bytesRead) return false;

    copied += bytesRead;
  }

  return true;
}

void cmdCp(char* args) {
  char* rawSrc = strtok(args, " ");
  char* rawDst = strtok(NULL, " ");
  if (!rawSrc || !rawDst) {
    Serial.println(F("Использование: cp <источник> <назначение>"));
    return;
  }

  resolvePath(rawSrc, pathBuf1, PATH_SIZE);
  resolvePath(rawDst, pathBuf2, PATH_SIZE);

  if (copyFileInternal(pathBuf1, pathBuf2)) {
    Serial.println(F("Файл скопирован."));
  } else {
    Serial.println(F("Ошибка копирования (проверьте путь и формат имени 8.3)."));
  }
}

void cmdMv(char* args) {
  char* rawSrc = strtok(args, " ");
  char* rawDst = strtok(NULL, " ");
  if (!rawSrc || !rawDst) {
    Serial.println(F("Использование: mv <источник> <назначение>"));
    return;
  }

  resolvePath(rawSrc, pathBuf1, PATH_SIZE);
  resolvePath(rawDst, pathBuf2, PATH_SIZE);

  if (copyFileInternal(pathBuf1, pathBuf2)) {
    if (SD.remove(pathBuf1)) {
      Serial.println(F("Файл перемещён / переименован."));
    } else {
      Serial.println(F("Скопировано, но не удалось удалить исходный файл."));
    }
  } else {
    Serial.println(F("Ошибка перемещения (проверьте путь и формат имени 8.3)."));
  }
}

void cmdMkdir(char* arg) {
  if (strlen(arg) == 0) {
    Serial.println(F("Использование: mkdir <путь>"));
    return;
  }
  resolvePath(arg, pathBuf1, PATH_SIZE);

  if (SD.mkdir(pathBuf1)) {
    Serial.println(F("Каталог создан."));
  } else {
    Serial.println(F("Ошибка создания каталога."));
  }
}

bool removeDirRecursive(const char* dirPath) {
  File dir = SD.open(dirPath);
  if (!dir || !dir.isDirectory()) {
    if (dir) dir.close();
    return false;
  }

  while (true) {
    File entry = dir.openNextFile();
    if (!entry) break;

    char fullPath[PATH_SIZE];
    strncpy(fullPath, dirPath, PATH_SIZE - 1);
    fullPath[PATH_SIZE - 1] = '\0';
    if (strcmp(fullPath, "/") != 0 && strlen(fullPath) < PATH_SIZE - 1) {
      strcat(fullPath, "/");
    }
    strncat(fullPath, entry.name(), PATH_SIZE - strlen(fullPath) - 1);

    if (entry.isDirectory()) {
      entry.close();
      removeDirRecursive(fullPath);
    } else {
      entry.close();
      SD.remove(fullPath);
    }
  }

  dir.close();

  if (strcmp(dirPath, "/") != 0) {
    return SD.rmdir(dirPath);
  }
  return true;
}

void cmdRmdir(char* arg) {
  if (strlen(arg) == 0) {
    Serial.println(F("Использование: rmdir <путь>"));
    return;
  }
  resolvePath(arg, pathBuf1, PATH_SIZE);

  if (strcmp(pathBuf1, "/") == 0) {
    Serial.println(F("Ошибка: нельзя удалить корень /."));
    return;
  }

  if (removeDirRecursive(pathBuf1)) {
    Serial.println(F("Каталог удалён."));
  } else {
    Serial.println(F("Ошибка удаления каталога."));
  }
}

void cmdRm(char* arg) {
  if (strlen(arg) == 0) {
    Serial.println(F("Использование: rm <файл>"));
    return;
  }
  resolvePath(arg, pathBuf1, PATH_SIZE);

  if (SD.remove(pathBuf1)) {
    Serial.println(F("Файл удалён."));
  } else {
    Serial.println(F("Ошибка удаления."));
  }
}

void cmdExists(char* arg) {
  if (strlen(arg) == 0) {
    Serial.println(F("Использование: exists <путь>"));
    return;
  }
  resolvePath(arg, pathBuf1, PATH_SIZE);

  if (SD.exists(pathBuf1)) {
    Serial.println(F("Объект найден."));
  } else {
    Serial.println(F("Объект не найден."));
  }
}

void cmdSize(char* arg) {
  if (strlen(arg) == 0) {
    Serial.println(F("Использование: size <путь>"));
    return;
  }
  resolvePath(arg, pathBuf1, PATH_SIZE);

  File myFile = SD.open(pathBuf1, FILE_READ);
  if (!myFile) {
    Serial.println(F("Ошибка: файл не найден."));
    return;
  }
  if (myFile.isDirectory()) {
    Serial.println(F("Объект является каталогом."));
  } else {
    Serial.print(F("Размер: "));
    Serial.print(myFile.size());
    Serial.println(F(" байт"));
  }
  myFile.close();
}

void parseCommand(char* input) {
  while (*input == ' ') input++;
  if (strlen(input) == 0) {
    printPrompt();
    return;
  }

  char* cmd = strtok(input, " ");
  char* arg = strtok(NULL, "");
  if (!arg) arg = (char*)"";
  while (*arg == ' ') arg++;

  if (strcmp(cmd, "help") == 0) {
    printHelp();
  } else if (strcmp(cmd, "clear") == 0) {
    Serial.print(F("\033[2J\033[H"));
    Serial.println(F("(Очистка экрана ANSI работает только в PuTTY / TeraTerm / VS Code)"));
  } else if (strcmp(cmd, "pwd") == 0) {
    Serial.println(currentDir);
  } else if (strcmp(cmd, "cd") == 0) {
    cmdCd(arg);
  } else if (strcmp(cmd, "ls") == 0) {
    cmdLs(arg);
  } else if (strcmp(cmd, "cat") == 0) {
    cmdCat(arg);
  } else if (strcmp(cmd, "hexdump") == 0) {
    cmdHexdump(arg);
  } else if (strcmp(cmd, "readbin") == 0) {
    cmdReadBin(arg);
  } else if (strcmp(cmd, "write") == 0) {
    cmdWrite(arg);
  } else if (strcmp(cmd, "touch") == 0) {
    cmdTouch(arg);
  } else if (strcmp(cmd, "cp") == 0) {
    cmdCp(arg);
  } else if (strcmp(cmd, "mv") == 0) {
    cmdMv(arg);
  } else if (strcmp(cmd, "mkdir") == 0) {
    cmdMkdir(arg);
  } else if (strcmp(cmd, "rmdir") == 0) {
    cmdRmdir(arg);
  } else if (strcmp(cmd, "rm") == 0) {
    cmdRm(arg);
  } else if (strcmp(cmd, "exists") == 0) {
    cmdExists(arg);
  } else if (strcmp(cmd, "size") == 0) {
    cmdSize(arg);
  } else {
    Serial.print(F("Неизвестная команда: "));
    Serial.println(cmd);
    Serial.println(F("Введите 'help' для списка команд."));
  }

  printPrompt();
}

void executeCurrentBuffer() {
  inputBuffer[bufferIndex] = '\0';
  Serial.println();
  parseCommand(inputBuffer);
  bufferIndex = 0;
}

void setup() {
  Serial.begin(9600);
  while (!Serial) { ; }

  Serial.println(F("\nИнициализация SD-карты..."));
  if (!SD.begin(CS)) {
    Serial.println(F("Ошибка инициализации карты! Проверьте подключение и питание."));
    while (true);
  }
  Serial.println(F("SD-карта готова к работе."));
  printHelp();
  printPrompt();
}

void loop() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    lastCharTime = millis();

    if (c == '\r' || c == '\n') {
      if (ignoreNextNewline && c == '\n') {
        ignoreNextNewline = false;
        continue;
      }
      if (c == '\r') ignoreNextNewline = true;

      if (bufferIndex > 0) {
        executeCurrentBuffer();
      } else {
        Serial.println();
        printPrompt();
      }
    } else if (c == '\b' || c == 127) {
      ignoreNextNewline = false;
      if (bufferIndex > 0) {
        bufferIndex--;
        Serial.print(F("\b \b"));
      }
    } else if (bufferIndex < BUFFER_SIZE - 1) {
      ignoreNextNewline = false;
      inputBuffer[bufferIndex++] = c;
      Serial.write(c);
    }
  }

  if (bufferIndex > 0 && (millis() - lastCharTime >= INPUT_TIMEOUT_MS)) {
    executeCurrentBuffer();
  }
}
