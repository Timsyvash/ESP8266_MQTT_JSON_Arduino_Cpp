#include "EspDrvV4.h"            // Підключає заголовок/бібліотеку "EspDrvV4.h"
#include <Arduino.h>             // Підключає заголовок/бібліотеку <Arduino.h>
#if defined(ARDUINO_ARCH_AVR)    // Умовна компіляція: перевіряє, чи зібрано проєкт під платформу ARDUINO_ARCH_AVR
#include <avr/wdt.h>             // Підключає заголовок/бібліотеку <avr/wdt.h>
#define FEED_WDT() wdt_reset()   // Макрос-функція FEED_WDT() для заданої дії
#elif defined(ESP8266)           // Альтернативна умова компіляції для платформи ESP8266
#include <ESP.h>                 // Підключає заголовок/бібліотеку <ESP.h>
#define FEED_WDT() ESP.wdtFeed() // Макрос-функція FEED_WDT() для заданої дії
#else                            // Гілка «інакше» для умовного блоку
#define FEED_WDT() ((void)0)     // Макрос-функція FEED_WDT() для заданої дії
#endif                           // Завершує умовний блок препроцесора
#include <ctype.h>               // Підключає заголовок/бібліотеку <ctype.h>

// Рівні логування (1 — увімкнено, 0 — вимкнено)
#define TRACE 0
#define DEBUG 0
#define WARNING 1
#define ERROR 1

// Макроси для виведення трасувальних повідомлень
#if TRACE
#define PRINTLN_TRACE(x)       \
  do                           \
  {                            \
    Serial.print(F("TRACE:")); \
    Serial.println(x);         \
  } while (0)
#define PRINT_TRACE(x)         \
  do                           \
  {                            \
    Serial.print(F("TRACE:")); \
    Serial.print(x);           \
  } while (0)
#else
#define PRINTLN_TRACE(x)
#define PRINT_TRACE(x)
#endif

// Макроси для виведення налагоджувальних повідомлень
#if DEBUG
#define PRINTLN_DEBUG(x)       \
  do                           \
  {                            \
    Serial.print(F("DEBUG:")); \
    Serial.println(x);         \
  } while (0)
#define PRINT_DEBUG(x)         \
  do                           \
  {                            \
    Serial.print(F("DEBUG:")); \
    Serial.print(x);           \
  } while (0)
#else
#define PRINTLN_DEBUG(x)
#define PRINT_DEBUG(x)
#endif

// Макроси для виведення попереджень
#if WARNING
#define PRINTLN_WARNING(x)    \
  do                          \
  {                           \
    Serial.print(F("WARN:")); \
    Serial.println(x);        \
  } while (0)
#define PRINT_WARNING(x)      \
  do                          \
  {                           \
    Serial.print(F("WARN:")); \
    Serial.print(x);          \
  } while (0)
#else
#define PRINTLN_WARNING(x)
#define PRINT_WARNING(x)
#endif

// Макроси для виведення повідомлень про помилки
#if ERROR
#define PRINTLN_ERROR(x)       \
  do                           \
  {                            \
    Serial.print(F("ERROR:")); \
    Serial.println(x);         \
  } while (0)
#define PRINT_ERROR(x)         \
  do                           \
  {                            \
    Serial.print(F("ERROR:")); \
    Serial.print(x);           \
  } while (0)
#else
#define PRINTLN_ERROR(x)
#define PRINT_ERROR(x)
#endif

EspDrvV4::EspDrvV4(Stream *serial) // Продовжує цикл, поки залишок довжини більший за 0
{                                  // Початок блоку коду
  this->serial = serial;           // Зберігає вказівник на послідовний порт для обміну даними з модулем
} // Кінець блоку коду

int EspDrvV4::CompareRingBuffer(const char *input)                                     // Продовжує цикл, поки залишок довжини більший за 0
{                                                                                      // Початок блоку коду
  uint8_t length = strlen(input);                                                      // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t start = (ringBufferTail - length + ringBufferLength) % ringBufferLength;     // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t i = 0;                                                                       // Продовжує цикл, поки залишок довжини більший за 0
  for (; i < length; i++)                                                              // Продовжує цикл, поки залишок довжини більший за 0
  {                                                                                    // Початок блоку коду
    if (tolower((unsigned char)ringBuffer[start]) != tolower((unsigned char)input[i])) // Продовжує цикл, поки залишок довжини більший за 0
    {                                                                                  // Початок блоку коду
      return 1;                                                                        // Повертає результат виразу 1
    } // Кінець блоку коду
    start = (start + 1) % ringBufferLength; // Продовжує цикл, поки залишок довжини більший за 0
  } // Кінець блоку коду
  return 0; // Повертає результат виразу 0
} // Кінець блоку коду

void EspDrvV4::ResetBuffer(uint8_t *buffer, uint16_t length) // Продовжує цикл, поки залишок довжини більший за 0
{                                                            // Початок блоку коду
  if (buffer == nullptr)                                     // Продовжує цикл, поки залишок довжини більший за 0
  {                                                          // Початок блоку коду
    return;                                                  // Достроково виходить із поточної функції
  } // Кінець блоку коду
  memset(buffer, 0, length); // Продовжує цикл, поки залишок довжини більший за 0
} // Кінець блоку коду

void EspDrvV4::CheckTimeout()                       // Продовжує цикл, поки залишок довжини більший за 0
{                                                   // Початок блоку коду
  switch (this->state)                              // Продовжує цикл, поки залишок довжини більший за 0
  {                                                 // Початок блоку коду
  case EspV4ReadState::STATUS:                      // Продовжує цикл, поки залишок довжини більший за 0
    if (millis() - statusTimer > 1000)              // Продовжує цикл, поки залишок довжини більший за 0
    {                                               // Початок блоку коду
      PRINTLN_WARNING(F("Status timout expired.")); // Продовжує цикл, поки залишок довжини більший за 0
      this->state = EspV4ReadState::IDLE;           // Продовжує цикл, поки залишок довжини більший за 0
      statusCounter = 0;                            // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
    break;                                                                                // Перериває поточний цикл або гілку switch
  case EspV4ReadState::DATA:                                                              // Продовжує цикл, поки залишок довжини більший за 0
  case EspV4ReadState::DATA_LENGTH:                                                       // Продовжує цикл, поки залишок довжини більший за 0
  {                                                                                       // Початок блоку коду
    bool interByte = millis() - startDataReadMillis > interByteTimeoutMs;                 // Продовжує цикл, поки залишок довжини більший за 0
    bool cumulative = false;                                                              // Продовжує цикл, поки залишок довжини більший за 0
    if (receivedDataLength > 0)                                                           // Продовжує цикл, поки залишок довжини більший за 0
    {                                                                                     // Початок блоку коду
      unsigned long expectedDataTime =                                                    // Продовжує цикл, поки залишок довжини більший за 0
          (unsigned long)receivedDataLength * PER_BYTE_BUDGET_MS + fixedTimeoutReserveMs; // Продовжує цикл, поки залишок довжини більший за 0
      cumulative = millis() - dataStartedMillis > expectedDataTime;                       // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
    if (interByte || cumulative)                               // Продовжує цикл, поки залишок довжини більший за 0
    {                                                          // Початок блоку коду
      PRINTLN_WARNING(F("Data timout expired."));              // Продовжує цикл, поки залишок довжини більший за 0
      this->state = EspV4ReadState::IDLE;                      // Продовжує цикл, поки залишок довжини більший за 0
      dataRead = 0;                                            // Продовжує цикл, поки залишок довжини більший за 0
      receivedDataLength = 0;                                  // Продовжує цикл, поки залишок довжини більший за 0
      ignoreReceivedData = false;                              // Продовжує цикл, поки залишок довжини більший за 0
      ResetBuffer(receivedDataBuffer, receivedDataBufferSize); // Продовжує цикл, поки залишок довжини більший за 0
      if (this->DataTimeout != nullptr)                        // Продовжує цикл, поки залишок довжини більший за 0
      {                                                        // Початок блоку коду
        this->DataTimeout();                                   // Продовжує цикл, поки залишок довжини більший за 0
      } // Кінець блоку коду
    } // Кінець блоку коду
  } // Кінець блоку коду
  break;                                          // Перериває поточний цикл або гілку switch
  case EspV4ReadState::BUSY:                      // Продовжує цикл, поки залишок довжини більший за 0
    if (millis() - busyTime > busyTimeout)        // Продовжує цикл, поки залишок довжини більший за 0
    {                                             // Початок блоку коду
      PRINTLN_WARNING(F("Busy timout expired.")); // Продовжує цикл, поки залишок довжини більший за 0
      this->state = EspV4ReadState::IDLE;         // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
    break; // Перериває поточний цикл або гілку switch
  } // Кінець блоку коду
} // Кінець блоку коду

void EspDrvV4::Loop()       // Продовжує цикл, поки залишок довжини більший за 0
{                           // Початок блоку коду
  if (closeRequested)       // Продовжує цикл, поки залишок довжини більший за 0
  {                         // Початок блоку коду
    closeRequested = false; // Продовжує цикл, поки залишок довжини більший за 0
    Close();                // Продовжує цикл, поки залишок довжини більший за 0
  } // Кінець блоку коду
  CheckTimeout();                   // Продовжує цикл, поки залишок довжини більший за 0
  while (this->serial->available()) // Продовжує цикл, поки залишок довжини більший за 0
  {                                 // Початок блоку коду
    CheckTimeout();                 // Продовжує цикл, поки залишок довжини більший за 0
    int raw = this->serial->read(); // Продовжує цикл, поки залишок довжини більший за 0
    if (raw == -1)                  // Продовжує цикл, поки залишок довжини більший за 0
    {                               // Початок блоку коду
      continue;                     // Переходить до наступної ітерації поточного циклу
    } // Кінець блоку коду
#if TRACE                                                    // Продовжує цикл, поки залишок довжини більший за 0
    if ((raw >= 32 && raw <= 126) || raw == 13 || raw == 10) // Продовжує цикл, поки залишок довжини більший за 0
    {                                                        // Початок блоку коду
      Serial.print((char)raw);                               // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
    else                 // Продовжує цикл, поки залишок довжини більший за 0
    {                    // Початок блоку коду
      Serial.print("|"); // Продовжує цикл, поки залишок довжини більший за 0
      Serial.print(raw); // Продовжує цикл, поки залишок довжини більший за 0
      Serial.print("|"); // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
#endif                                         // Завершує умовний блок препроцесора
    char c = (char)raw;                        // Продовжує цикл, поки залишок довжини більший за 0
    rxSinceCmd = true;                         // Продовжує цикл, поки залишок довжини більший за 0
    moduleLost = false;                        // Продовжує цикл, поки залишок довжини більший за 0
    switch (this->state)                       // Продовжує цикл, поки залишок довжини більший за 0
    {                                          // Початок блоку коду
    case EspV4ReadState::STATUS:               // Продовжує цикл, поки залишок довжини більший за 0
      if (c >= '0' && c <= '5')                // Продовжує цикл, поки залишок довжини більший за 0
      {                                        // Початок блоку коду
        lastConnectionStatus = (int)(c - '0'); // Продовжує цикл, поки залишок довжини більший за 0
        PRINT_DEBUG("Connection status ");     // Продовжує цикл, поки залишок довжини більший за 0
        PRINTLN_DEBUG(lastConnectionStatus);   // Продовжує цикл, поки залишок довжини більший за 0
        this->state = EspV4ReadState::IDLE;    // Продовжує цикл, поки залишок довжини більший за 0
        continue;                              // Переходить до наступної ітерації поточного циклу
      } // Кінець блоку коду
      else                                                      // Продовжує цикл, поки залишок довжини більший за 0
      {                                                         // Початок блоку коду
        statusCounter++;                                        // Продовжує цикл, поки залишок довжини більший за 0
        if (statusCounter > 5 || millis() - statusTimer > 1000) // Продовжує цикл, поки залишок довжини більший за 0
        {                                                       // Початок блоку коду
          statusCounter = 0;                                    // Продовжує цикл, поки залишок довжини більший за 0
          this->state = EspV4ReadState::IDLE;                   // Продовжує цикл, поки залишок довжини більший за 0
          continue;                                             // Переходить до наступної ітерації поточного циклу
        } // Кінець блоку коду
      } // Кінець блоку коду
      break;                                                              // Перериває поточний цикл або гілку switch
    case EspV4ReadState::CWJAP:                                           // Продовжує цикл, поки залишок довжини більший за 0
      if (c == '\r' || c == '\n')                                         // Продовжує цикл, поки залишок довжини більший за 0
      {                                                                   // Початок блоку коду
        if (cwjapCommaCount == 3)                                         // Продовжує цикл, поки залишок довжини більший за 0
        {                                                                 // Початок блоку коду
          lastRssi = cwjapRssiNeg ? -cwjapRssiAcc : (int8_t)cwjapRssiAcc; // Продовжує цикл, поки залишок довжини більший за 0
          PRINT_DEBUG("RSSI ");                                           // Продовжує цикл, поки залишок довжини більший за 0
          PRINTLN_DEBUG(lastRssi);                                        // Продовжує цикл, поки залишок довжини більший за 0
        } // Кінець блоку коду
        this->state = EspV4ReadState::IDLE; // Продовжує цикл, поки залишок довжини більший за 0
        continue;                           // Переходить до наступної ітерації поточного циклу
      } // Кінець блоку коду
      if (c == '"')                     // Продовжує цикл, поки залишок довжини більший за 0
      {                                 // Початок блоку коду
        cwjapInQuotes = !cwjapInQuotes; // Продовжує цикл, поки залишок довжини більший за 0
      } // Кінець блоку коду
      else if (c == ',' && !cwjapInQuotes)                                // Продовжує цикл, поки залишок довжини більший за 0
      {                                                                   // Початок блоку коду
        if (cwjapCommaCount == 3)                                         // Продовжує цикл, поки залишок довжини більший за 0
        {                                                                 // Початок блоку коду
          lastRssi = cwjapRssiNeg ? -cwjapRssiAcc : (int8_t)cwjapRssiAcc; // Продовжує цикл, поки залишок довжини більший за 0
          PRINT_DEBUG("RSSI ");                                           // Продовжує цикл, поки залишок довжини більший за 0
          PRINTLN_DEBUG(lastRssi);                                        // Продовжує цикл, поки залишок довжини більший за 0
        } // Кінець блоку коду
        cwjapCommaCount++; // Продовжує цикл, поки залишок довжини більший за 0
      } // Кінець блоку коду
      else if (cwjapCommaCount == 3) // Продовжує цикл, поки залишок довжини більший за 0
      {                              // Початок блоку коду
        if (c == '-')                // Продовжує цикл, поки залишок довжини більший за 0
        {                            // Початок блоку коду
          cwjapRssiNeg = true;       // Продовжує цикл, поки залишок довжини більший за 0
        } // Кінець блоку коду
        else if (c >= '0' && c <= '9')                  // Продовжує цикл, поки залишок довжини більший за 0
        {                                               // Початок блоку коду
          cwjapRssiAcc = cwjapRssiAcc * 10 + (c - '0'); // Продовжує цикл, поки залишок довжини більший за 0
        } // Кінець блоку коду
      } // Кінець блоку коду
      continue;                                                // Переходить до наступної ітерації поточного циклу
    case EspV4ReadState::DATA_LENGTH:                          // Продовжує цикл, поки залишок довжини більший за 0
      startDataReadMillis = millis();                          // Продовжує цикл, поки залишок довжини більший за 0
      if (this->receivedDataBuffer == nullptr)                 // Продовжує цикл, поки залишок довжини більший за 0
      {                                                        // Початок блоку коду
        PRINTLN_ERROR(F("No data buffer, requesting close.")); // Продовжує цикл, поки залишок довжини більший за 0
        dataRead = 0;                                          // Продовжує цикл, поки залишок довжини більший за 0
        receivedDataLength = 0;                                // Продовжує цикл, поки залишок довжини більший за 0
        this->state = EspV4ReadState::IDLE;                    // Продовжує цикл, поки залишок довжини більший за 0
        closeRequested = true;                                 // Продовжує цикл, поки залишок довжини більший за 0
        return;                                                // Достроково виходить із поточної функції
      } // Кінець блоку коду
      if (dataRead > 6)                                              // Продовжує цикл, поки залишок довжини більший за 0
      {                                                              // Початок блоку коду
        PRINTLN_ERROR(F("Data length too long, requesting close.")); // Продовжує цикл, поки залишок довжини більший за 0
        dataRead = 0;                                                // Продовжує цикл, поки залишок довжини більший за 0
        receivedDataLength = 0;                                      // Продовжує цикл, поки залишок довжини більший за 0
        ResetBuffer(receivedDataBuffer, receivedDataBufferSize);     // Продовжує цикл, поки залишок довжини більший за 0
        this->state = EspV4ReadState::IDLE;                          // Продовжує цикл, поки залишок довжини більший за 0
        closeRequested = true;                                       // Продовжує цикл, поки залишок довжини більший за 0
        return;                                                      // Достроково виходить із поточної функції
      } // Кінець блоку коду
      if (c == ':')                                                                  // Продовжує цикл, поки залишок довжини більший за 0
      {                                                                              // Початок блоку коду
        receivedDataBuffer[dataRead++] = '\0';                                       // Продовжує цикл, поки залишок довжини більший за 0
        int result = sscanf((char *)receivedDataBuffer, "%hu", &receivedDataLength); // Продовжує цикл, поки залишок довжини більший за 0
        PRINT_DEBUG("Data length ");                                                 // Продовжує цикл, поки залишок довжини більший за 0
        PRINTLN_DEBUG(receivedDataLength);                                           // Продовжує цикл, поки залишок довжини більший за 0
        if (result != 1 || receivedDataLength == 0)                                  // Продовжує цикл, поки залишок довжини більший за 0
        {                                                                            // Початок блоку коду
          PRINTLN_ERROR(F("Invalid data length, requesting close."));                // Продовжує цикл, поки залишок довжини більший за 0
          dataRead = 0;                                                              // Продовжує цикл, поки залишок довжини більший за 0
          receivedDataLength = 0;                                                    // Продовжує цикл, поки залишок довжини більший за 0
          ResetBuffer(receivedDataBuffer, receivedDataBufferSize);                   // Продовжує цикл, поки залишок довжини більший за 0
          this->state = EspV4ReadState::IDLE;                                        // Продовжує цикл, поки залишок довжини більший за 0
          closeRequested = true;                                                     // Продовжує цикл, поки залишок довжини більший за 0
          return;                                                                    // Достроково виходить із поточної функції
        } // Кінець блоку коду
        if (receivedDataLength > maxAllowedDataLength)               // Продовжує цикл, поки залишок довжини більший за 0
        {                                                            // Початок блоку коду
          PRINT_WARNING(F("Data length exceeds limit, draining: ")); // Продовжує цикл, поки залишок довжини більший за 0
          PRINTLN_WARNING(receivedDataLength);                       // Продовжує цикл, поки залишок довжини більший за 0
          dataRead = 0;                                              // Продовжує цикл, поки залишок довжини більший за 0
          ignoreReceivedData = true;                                 // Продовжує цикл, поки залишок довжини більший за 0
          this->state = EspV4ReadState::DATA;                        // Продовжує цикл, поки залишок довжини більший за 0
          startDataReadMillis = millis();                            // Продовжує цикл, поки залишок довжини більший за 0
          continue;                                                  // Переходить до наступної ітерації поточного циклу
        } // Кінець блоку коду
        dataRead = 0;                                                    // Продовжує цикл, поки залишок довжини більший за 0
        if (receivedDataBufferSize < receivedDataLength)                 // Продовжує цикл, поки залишок довжини більший за 0
        {                                                                // Початок блоку коду
          PRINT_DEBUG(F("Need data buffer allocation. Current size: ")); // Продовжує цикл, поки залишок довжини більший за 0
          PRINT_DEBUG(receivedDataBufferSize);                           // Продовжує цикл, поки залишок довжини більший за 0
          PRINT_DEBUG(F(". New size: "));                                // Продовжує цикл, поки залишок довжини більший за 0
          PRINTLN_DEBUG(receivedDataLength);                             // Продовжує цикл, поки залишок довжини більший за 0
          // Starý buffer se uvolní PŘED alokací nového. Jeho obsah už není
          // potřeba (délka je vyparsovaná, následuje ResetBuffer), a držet
          // obě alokace zároveň je na AVR s pár stovkami bajtů haldy zbytečné
          // riziko.
          uint16_t previousSize = this->receivedDataBufferSize;       // Продовжує цикл, поки залишок довжини більший за 0
          delete[] this->receivedDataBuffer;                          // Продовжує цикл, поки залишок довжини більший за 0
          this->receivedDataBuffer = new uint8_t[receivedDataLength]; // Продовжує цикл, поки залишок довжини більший за 0
          if (this->receivedDataBuffer != nullptr)                    // Продовжує цикл, поки залишок довжини більший за 0
          {                                                           // Початок блоку коду
            this->receivedDataBufferSize = receivedDataLength;        // Продовжує цикл, поки залишок довжини більший за 0
            memAllocFailCount = 0;                                    // Продовжує цикл, поки залишок довжини більший за 0
          } // Кінець блоку коду
          else                                                                                        // Продовжує цикл, поки залишок довжини більший за 0
          {                                                                                           // Початок блоку коду
            PRINT_ERROR(F("Error in data buffer allocation. Expected size: "));                       // Продовжує цикл, поки залишок довжини більший за 0
            PRINT_ERROR(receivedDataLength);                                                          // Продовжує цикл, поки залишок довжини більший за 0
            PRINT_ERROR(F(". Current size: "));                                                       // Продовжує цикл, поки залишок довжини більший за 0
            PRINTLN_ERROR(previousSize);                                                              // Продовжує цикл, поки залишок довжини більший за 0
            memAllocFailCount = memAllocFailCount == 255 ? memAllocFailCount : memAllocFailCount + 1; // Продовжує цикл, поки залишок довжини більший за 0
            this->receivedDataBuffer = new uint8_t[previousSize];                                     // Продовжує цикл, поки залишок довжини більший за 0
            this->receivedDataBufferSize = this->receivedDataBuffer != nullptr ? previousSize : 0;    // Продовжує цикл, поки залишок довжини більший за 0
            // Zprávu je nutné dočíst i bez bufferu, jinak by se zbytek
            // payloadu parsoval jako AT odpovědi a stream by se rozsypal.
            dataRead = 0;                       // Продовжує цикл, поки залишок довжини більший за 0
            ignoreReceivedData = true;          // Продовжує цикл, поки залишок довжини більший за 0
            startDataReadMillis = millis();     // Продовжує цикл, поки залишок довжини більший за 0
            this->state = EspV4ReadState::DATA; // Продовжує цикл, поки залишок довжини більший за 0
            continue;                           // Переходить до наступної ітерації поточного циклу
          } // Кінець блоку коду
        } // Кінець блоку коду
        startDataReadMillis = millis();                          // Продовжує цикл, поки залишок довжини більший за 0
        ResetBuffer(receivedDataBuffer, receivedDataBufferSize); // Продовжує цикл, поки залишок довжини більший за 0
        dataRead = 0;                                            // Продовжує цикл, поки залишок довжини більший за 0
        this->state = EspV4ReadState::DATA;                      // Продовжує цикл, поки залишок довжини більший за 0
      } // Кінець блоку коду
      else                                          // Продовжує цикл, поки залишок довжини більший за 0
      {                                             // Початок блоку коду
        if (c >= '0' && c <= '9')                   // Продовжує цикл, поки залишок довжини більший за 0
        {                                           // Початок блоку коду
          this->receivedDataBuffer[dataRead++] = c; // Продовжує цикл, поки залишок довжини більший за 0
        } // Кінець блоку коду
      } // Кінець блоку коду
      break;                                         // Перериває поточний цикл або гілку switch
    case EspV4ReadState::DATA:                       // Продовжує цикл, поки залишок довжини більший за 0
      if (!ignoreReceivedData)                       // Продовжує цикл, поки залишок довжини більший за 0
      {                                              // Початок блоку коду
        receivedDataBuffer[dataRead] = (uint8_t)raw; // Продовжує цикл, поки залишок довжини більший за 0
      } // Кінець блоку коду
      dataRead++;                                    // Продовжує цикл, поки залишок довжини більший за 0
      startDataReadMillis = millis();                // Продовжує цикл, поки залишок довжини більший за 0
      if (dataRead == receivedDataLength)            // Продовжує цикл, поки залишок довжини більший за 0
      {                                              // Початок блоку коду
        PRINTLN_DEBUG(F("Read all received data.")); // Продовжує цикл, поки залишок довжини більший за 0
        if (ignoreReceivedData)                      // Продовжує цикл, поки залишок довжини більший за 0
        {                                            // Початок блоку коду
          if (this->DataIgnored != nullptr)          // Продовжує цикл, поки залишок довжини більший за 0
          {                                          // Початок блоку коду
            this->DataIgnored(receivedDataLength);   // Продовжує цикл, поки залишок довжини більший за 0
          } // Кінець блоку коду
          ignoreReceivedData = false; // Продовжує цикл, поки залишок довжини більший за 0
        } // Кінець блоку коду
        else                                                            // Продовжує цикл, поки залишок довжини більший за 0
        {                                                               // Початок блоку коду
          if (this->DataReceived != nullptr)                            // Продовжує цикл, поки залишок довжини більший за 0
          {                                                             // Початок блоку коду
            this->DataReceived(receivedDataBuffer, receivedDataLength); // Продовжує цикл, поки залишок довжини більший за 0
          } // Кінець блоку коду
          ResetBuffer(receivedDataBuffer, receivedDataBufferSize); // Продовжує цикл, поки залишок довжини більший за 0
        } // Кінець блоку коду
        dataRead = 0;                                                                 // Продовжує цикл, поки залишок довжини більший за 0
        receivedDataLength = 0;                                                       // Продовжує цикл, поки залишок довжини більший за 0
        statusRead = millis();                                                        // Продовжує цикл, поки залишок довжини більший за 0
        this->state = busyTryCount > 0 ? EspV4ReadState::BUSY : EspV4ReadState::IDLE; // Продовжує цикл, поки залишок довжини більший за 0
        continue;                                                                     // Переходить до наступної ітерації поточного циклу
      } // Кінець блоку коду
      PRINT_TRACE(F("Read "));           // Продовжує цикл, поки залишок довжини більший за 0
      PRINT_TRACE(dataRead);             // Продовжує цикл, поки залишок довжини більший за 0
      PRINT_TRACE(F("/"));               // Продовжує цикл, поки залишок довжини більший за 0
      PRINTLN_TRACE(receivedDataLength); // Продовжує цикл, поки залишок довжини більший за 0
      continue;                          // Переходить до наступної ітерації поточного циклу
    } // Кінець блоку коду
    if (c >= 32 && c <= 126)                                        // Продовжує цикл, поки залишок довжини більший за 0
    {                                                               // Початок блоку коду
      ringBuffer[ringBufferTail] = c;                               // Продовжує цикл, поки залишок довжини більший за 0
      ringBufferTail = (ringBufferTail + 1) % ringBufferLength;     // Продовжує цикл, поки залишок довжини більший за 0
      lineLength = lineLength == 255 ? lineLength : lineLength + 1; // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
    else if (c == '\r' || c == '\n') // Продовжує цикл, поки залишок довжини більший за 0
    {                                // Початок блоку коду
      lineLength = 0;                // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
    if ((this->state == EspV4ReadState::IDLE || this->state == EspV4ReadState::BUSY) && this->expectedTag != nullptr) // Продовжує цикл, поки залишок довжини більший за 0
    {                                                                                                                 // Початок блоку коду
      if (CompareRingBuffer(this->expectedTag) == 0)                                                                  // Продовжує цикл, поки залишок довжини більший за 0
      {                                                                                                               // Початок блоку коду
        PRINT_DEBUG(F("Tag recognized "));                                                                            // Продовжує цикл, поки залишок довжини більший за 0
        PRINTLN_DEBUG(this->expectedTag);                                                                             // Продовжує цикл, поки залишок довжини більший за 0
        TagReceived(this->expectedTag);                                                                               // Продовжує цикл, поки залишок довжини більший за 0
        this->expectedTag = nullptr;                                                                                  // Продовжує цикл, поки залишок довжини більший за 0
        if (this->state == EspV4ReadState::BUSY)                                                                      // Продовжує цикл, поки залишок довжини більший за 0
        {                                                                                                             // Початок блоку коду
          busyTimeout = 0;                                                                                            // Продовжує цикл, поки залишок довжини більший за 0
          busyTryCount = 0;                                                                                           // Продовжує цикл, поки залишок довжини більший за 0
          this->state = EspV4ReadState::IDLE;                                                                         // Продовжує цикл, поки залишок довжини більший за 0
        } // Кінець блоку коду
        return; // Достроково виходить із поточної функції
      } // Кінець блоку коду
    } // Кінець блоку коду
    if (CompareRingBuffer("+IPD,") == 0)                                           // Продовжує цикл, поки залишок довжини більший за 0
    {                                                                              // Початок блоку коду
      PRINTLN_DEBUG(F("+IPD"));                                                    // Продовжує цикл, поки залишок довжини більший за 0
      ringBufferTail = (ringBufferTail - 5 + ringBufferLength) % ringBufferLength; // Продовжує цикл, поки залишок довжини більший за 0
      dataRead = 0;                                                                // Продовжує цикл, поки залишок довжини більший за 0
      startDataReadMillis = millis();                                              // Продовжує цикл, поки залишок довжини більший за 0
      dataStartedMillis = millis();                                                // Продовжує цикл, поки залишок довжини більший за 0
      this->lastState = this->state;                                               // Продовжує цикл, поки залишок довжини більший за 0
      this->state = EspV4ReadState::DATA_LENGTH;                                   // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
    else if (CompareRingBuffer("+CWJAP:") == 0 && (this->state == EspV4ReadState::IDLE || this->state == EspV4ReadState::BUSY) && !cwjapFound) // Продовжує цикл, поки залишок довжини більший за 0
    {                                                                                                                                          // Початок блоку коду
      PRINTLN_DEBUG(F("+CWJAP"));                                                                                                              // Продовжує цикл, поки залишок довжини більший за 0
      cwjapFound = true;                                                                                                                       // Продовжує цикл, поки залишок довжини більший за 0
      cwjapCommaCount = 0;                                                                                                                     // Продовжує цикл, поки залишок довжини більший за 0
      cwjapRssiAcc = 0;                                                                                                                        // Продовжує цикл, поки залишок довжини більший за 0
      cwjapRssiNeg = false;                                                                                                                    // Продовжує цикл, поки залишок довжини більший за 0
      cwjapInQuotes = false;                                                                                                                   // Продовжує цикл, поки залишок довжини більший за 0
      busyTimeout = 0;                                                                                                                         // Продовжує цикл, поки залишок довжини більший за 0
      busyTryCount = 0;                                                                                                                        // Продовжує цикл, поки залишок довжини більший за 0
      this->state = EspV4ReadState::CWJAP;                                                                                                     // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
    else if (CompareRingBuffer("STATUS:") == 0 && (this->state == EspV4ReadState::IDLE || this->state == EspV4ReadState::BUSY) && !statusFound) // Продовжує цикл, поки залишок довжини більший за 0
    {                                                                                                                                           // Початок блоку коду
      PRINTLN_DEBUG(F("STATUS"));                                                                                                               // Продовжує цикл, поки залишок довжини більший за 0
      statusTimer = millis();                                                                                                                   // Продовжує цикл, поки залишок довжини більший за 0
      statusCounter = 0;                                                                                                                        // Продовжує цикл, поки залишок довжини більший за 0
      statusFound = true;                                                                                                                       // Продовжує цикл, поки залишок довжини більший за 0
      busyTimeout = 0;                                                                                                                          // Продовжує цикл, поки залишок довжини більший за 0
      busyTryCount = 0;                                                                                                                         // Продовжує цикл, поки залишок довжини більший за 0
      this->state = EspV4ReadState::STATUS;                                                                                                     // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
    else if (CompareRingBuffer("CLOSED") == 0 && (this->state == EspV4ReadState::IDLE || this->state == EspV4ReadState::BUSY)) // Продовжує цикл, поки залишок довжини більший за 0
    {                                                                                                                          // Початок блоку коду
      PRINTLN_DEBUG(F("CLOSED"));                                                                                              // Продовжує цикл, поки залишок довжини більший за 0
      if (this->state == EspV4ReadState::BUSY)                                                                                 // Продовжує цикл, поки залишок довжини більший за 0
      {                                                                                                                        // Початок блоку коду
        busyTimeout = 0;                                                                                                       // Продовжує цикл, поки залишок довжини більший за 0
        busyTryCount = 0;                                                                                                      // Продовжує цикл, поки залишок довжини більший за 0
        this->state = EspV4ReadState::IDLE;                                                                                    // Продовжує цикл, поки залишок довжини більший за 0
      } // Кінець блоку коду
      lastConnectionStatus = 4; // Продовжує цикл, поки залишок довжини більший за 0
      statusRead = millis();    // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
    else if (lineLength == 5 && CompareRingBuffer("ready") == 0 && (this->state == EspV4ReadState::IDLE || this->state == EspV4ReadState::BUSY)) // Продовжує цикл, поки залишок довжини більший за 0
    {                                                                                                                                            // Початок блоку коду
      PRINTLN_WARNING(F("Module restarted"));                                                                                                    // Продовжує цикл, поки залишок довжини більший за 0
      initialized = false;                                                                                                                       // Продовжує цикл, поки залишок довжини більший за 0
      timeSynced = false;                                                                                                                        // Продовжує цикл, поки залишок довжини більший за 0
      lastConnectionStatus = 0;                                                                                                                  // Продовжує цикл, поки залишок довжини більший за 0
      statusRead = millis();                                                                                                                     // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
    else if (CompareRingBuffer("BUSY") == 0 && this->state == EspV4ReadState::IDLE) // Продовжує цикл, поки залишок довжини більший за 0
    {                                                                               // Початок блоку коду
      PRINTLN_WARNING(F("BUSY"));                                                   // Продовжує цикл, поки залишок довжини більший за 0
      if (this->OnBusy != nullptr)                                                  // Продовжує цикл, поки залишок довжини більший за 0
      {                                                                             // Початок блоку коду
        this->OnBusy(busyTryCount);                                                 // Продовжує цикл, поки залишок довжини більший за 0
      } // Кінець блоку коду
      busyTryCount++;                                                        // Продовжує цикл, поки залишок довжини більший за 0
      busyTimeout = std::min<unsigned long>(                                 // Продовжує цикл, поки залишок довжини більший за 0
          busyTimeout * 2UL + static_cast<unsigned long>(random(200, 1000)), // Продовжує цикл, поки залишок довжини більший за 0
          5000UL);                                                           // Продовжує цикл, поки залишок довжини більший за 0
      busyTime = millis();                                                   // Продовжує цикл, поки залишок довжини більший за 0
      this->state = EspV4ReadState::BUSY;                                    // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
  } // Кінець блоку коду
} // Кінець блоку коду

void EspDrvV4::Init(uint8_t receivedBufferSize,               // Продовжує цикл, поки залишок довжини більший за 0
                    uint16_t maxAllowedDataLength,            // Продовжує цикл, поки залишок довжини більший за 0
                    unsigned long interByteTimeoutMs,         // Продовжує цикл, поки залишок довжини більший за 0
                    unsigned long fixedTimeoutReserveMs)      // Продовжує цикл, поки залишок довжини більший за 0
{                                                             // Початок блоку коду
  this->maxAllowedDataLength = maxAllowedDataLength;          // Продовжує цикл, поки залишок довжини більший за 0
  this->interByteTimeoutMs = interByteTimeoutMs;              // Продовжує цикл, поки залишок довжини більший за 0
  this->fixedTimeoutReserveMs = fixedTimeoutReserveMs;        // Продовжує цикл, поки залишок довжини більший за 0
  this->receivedDataBuffer = new uint8_t[receivedBufferSize]; // Продовжує цикл, поки залишок довжини більший за 0
  this->receivedDataBufferSize = receivedBufferSize;          // Продовжує цикл, поки залишок довжини більший за 0
  InitModule(10000);                                          // Продовжує цикл, поки залишок довжини більший за 0
} // Кінець блоку коду

bool EspDrvV4::WaitForModule(unsigned long timeout) // Продовжує цикл, поки залишок довжини більший за 0
{                                                   // Початок блоку коду
  unsigned long m = millis();                       // Продовжує цикл, поки залишок довжини більший за 0
  do                                                // Початок циклу кодування довжини (виконується хоча б 1 раз, навіть для довжини 0)
  {                                                 // Початок блоку коду
    if (this->SendCmd(F("AT"), "OK", 500))          // Продовжує цикл, поки залишок довжини більший за 0
    {                                               // Початок блоку коду
      return true;                                  // Повертає результат виразу true
    } // Кінець блоку коду
  } while (millis() - m < timeout); // Продовжує цикл, поки залишок довжини більший за 0
  return false; // Повертає результат виразу false
} // Кінець блоку коду

void EspDrvV4::InitModule(unsigned long waitTimeout) // Продовжує цикл, поки залишок довжини більший за 0
{                                                    // Початок блоку коду
  initialized = false;                               // Продовжує цикл, поки залишок довжини більший за 0
  timeSynced = false;                                // Продовжує цикл, поки залишок довжини більший за 0
  if (!WaitForModule(waitTimeout))                   // Продовжує цикл, поки залишок довжини більший за 0
  {                                                  // Початок блоку коду
    return;                                          // Достроково виходить із поточної функції
  } // Кінець блоку коду
  if (this->SendCmd(F("AT+RST"), "OK", 30000))                        // Продовжує цикл, поки залишок довжини більший за 0
  {                                                                   // Початок блоку коду
    delay(3000);                                                      // Призупиняє виконання на 3000 мс (3 с) для стабілізації модуля після перезапуску
    if (WaitForModule(10000) && this->SendCmd(F("ATE0"), "OK", 1000)) // Продовжує цикл, поки залишок довжини більший за 0
    {                                                                 // Початок блоку коду
      this->SendCmd(F("AT+CWAUTOCONN=0"), "OK", 1000);                // Продовжує цикл, поки залишок довжини більший за 0
      this->SendCmd(F("AT+SYSSTORE=0"), "OK", 1000);                  // Продовжує цикл, поки залишок довжини більший за 0
      this->SendCmd(F("AT+CWMODE=1"), "OK", 1000);                    // Продовжує цикл, поки залишок довжини більший за 0
      initialized = true;                                             // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
    GetConnectionStatus(true); // Продовжує цикл, поки залишок довжини більший за 0
  } // Кінець блоку коду
} // Кінець блоку коду

bool EspDrvV4::SyncTime()          // Продовжує цикл, поки залишок довжини більший за 0
{                                  // Початок блоку коду
  if (this->sntpServer == nullptr) // Продовжує цикл, поки залишок довжини більший за 0
  {                                // Початок блоку коду
    return true;                   // Повертає результат виразу true
  } // Кінець блоку коду
  timeSynced = this->SendCmd(F("AT+CIPSNTPCFG=1,%d,\"%s\""), "+TIME_UPDATED", 15000, // Продовжує цикл, поки залишок довжини більший за 0
                             (int)this->sntpTimezone, this->sntpServer);             // Продовжує цикл, поки залишок довжини більший за 0
  delay(100);                                                                        // Коротка затримка 100 мс між AT-командами для стабільної роботи модуля
  return timeSynced;                                                                 // Повертає результат виразу timeSynced
} // Кінець блоку коду

int EspDrvV4::Connect(const char *ssid, const char *password) // Продовжує цикл, поки залишок довжини більший за 0
{                                                             // Початок блоку коду
  if (!initialized)                                           // Продовжує цикл, поки залишок довжини більший за 0
  {                                                           // Початок блоку коду
    InitModule(1000);                                         // Продовжує цикл, поки залишок довжини більший за 0
    if (!initialized)                                         // Продовжує цикл, поки залишок довжини більший за 0
    {                                                         // Початок блоку коду
      return WL_DISCONNECTED;                                 // Повертає результат виразу WL_DISCONNECTED
    } // Кінець блоку коду
  } // Кінець блоку коду
  if (this->SendCmd(F("AT+CWJAP=\"%s\",\"%s\""), "OK", 10000, ssid, password)) // Продовжує цикл, поки залишок довжини більший за 0
  {                                                                            // Початок блоку коду
    delay(100);                                                                // Коротка затримка 100 мс між AT-командами для стабільної роботи модуля
    if (this->SendCmd(F("AT+CIPMUX=0"), "OK", 10000))                          // Продовжує цикл, поки залишок довжини більший за 0
    {                                                                          // Початок блоку коду
      delay(100);                                                              // Коротка затримка 100 мс між AT-командами для стабільної роботи модуля
      int status = GetConnectionStatus(true);                                  // Продовжує цикл, поки залишок довжини більший за 0
      if (status == WL_CONNECTED)                                              // Продовжує цикл, поки залишок довжини більший за 0
      {                                                                        // Початок блоку коду
        SyncTime();                                                            // Продовжує цикл, поки залишок довжини більший за 0
      } // Кінець блоку коду
      return status == WL_CONNECTED; // Повертає результат виразу status == WL_CONNECTED
    } // Кінець блоку коду
  } // Кінець блоку коду
  return WL_DISCONNECTED; // Повертає результат виразу WL_DISCONNECTED
} // Кінець блоку коду

void EspDrvV4::SetSecure(bool enabled, uint8_t authMode) // Продовжує цикл, поки залишок довжини більший за 0
{                                                        // Початок блоку коду
  this->secure = enabled;                                // Продовжує цикл, поки залишок довжини більший за 0
  this->sslAuthMode = authMode;                          // Продовжує цикл, поки залишок довжини більший за 0
} // Кінець блоку коду

void EspDrvV4::SetTimeSource(const char *server, int8_t timezone) // Продовжує цикл, поки залишок довжини більший за 0
{                                                                 // Початок блоку коду
  this->sntpServer = server;                                      // Продовжує цикл, поки залишок довжини більший за 0
  this->sntpTimezone = timezone;                                  // Продовжує цикл, поки залишок довжини більший за 0
} // Кінець блоку коду

bool EspDrvV4::SetTime(unsigned long unixTime)                          // Продовжує цикл, поки залишок довжини більший за 0
{                                                                       // Початок блоку коду
  return this->SendCmd(F("AT+SYSTIMESTAMP=%lu"), "OK", 1000, unixTime); // Повертає результат виразу this->SendCmd(F("AT+SYSTIMESTAMP=%lu"), "OK", 1000, unixTime)
} // Кінець блоку коду

int EspDrvV4::TCPConnect(const char *url, int port) // Продовжує цикл, поки залишок довжини більший за 0
{                                                   // Початок блоку коду
  if (!initialized)                                 // Продовжує цикл, поки залишок довжини більший за 0
  {                                                 // Початок блоку коду
    InitModule(1000);                               // Продовжує цикл, поки залишок довжини більший за 0
    return 0;                                       // Повертає результат виразу 0
  } // Кінець блоку коду
  if (this->secure)                 // Продовжує цикл, поки залишок довжини більший за 0
  {                                 // Початок блоку коду
    if (!timeSynced && !SyncTime()) // Продовжує цикл, поки залишок довжини більший за 0
    {                               // Початок блоку коду
      return 0;                     // Повертає результат виразу 0
    } // Кінець блоку коду
    if (!this->SendCmd(F("AT+CIPSSLCCONF=%d,0,0"), "OK", 1000, this->sslAuthMode)) // Продовжує цикл, поки залишок довжини більший за 0
    {                                                                              // Початок блоку коду
      return 0;                                                                    // Повертає результат виразу 0
    } // Кінець блоку коду
    delay(100);                                                     // Коротка затримка 100 мс між AT-командами для стабільної роботи модуля
    if (!this->SendCmd(F("AT+CIPSSLCSNI=\"%s\""), "OK", 1000, url)) // Продовжує цикл, поки залишок довжини більший за 0
    {                                                               // Початок блоку коду
      return 0;                                                     // Повертає результат виразу 0
    } // Кінець блоку коду
    delay(100);                                                                    // Коротка затримка 100 мс між AT-командами для стабільної роботи модуля
    if (this->SendCmd(F("AT+CIPSTART=\"SSL\",\"%s\",%d"), "OK", 20000, url, port)) // Продовжує цикл, поки залишок довжини більший за 0
    {                                                                              // Початок блоку коду
      delay(100);                                                                  // Коротка затримка 100 мс між AT-командами для стабільної роботи модуля
      GetClientStatus(true);                                                       // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
    else                  // Продовжує цикл, поки залишок довжини більший за 0
    {                     // Початок блоку коду
      timeSynced = false; // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
    return 0; // Повертає результат виразу 0
  } // Кінець блоку коду
  if (this->SendCmd(F("AT+CIPSTART=\"TCP\",\"%s\",%d"), "OK", 10000, url, port)) // Продовжує цикл, поки залишок довжини більший за 0
  {                                                                              // Початок блоку коду
    delay(100);                                                                  // Коротка затримка 100 мс між AT-командами для стабільної роботи модуля
    GetClientStatus(true);                                                       // Продовжує цикл, поки залишок довжини більший за 0
    return 0;                                                                    // Повертає результат виразу 0
  } // Кінець блоку коду
  return 0; // Повертає результат виразу 0
} // Кінець блоку коду

bool EspDrvV4::Write(uint8_t *data, uint16_t length)        // Продовжує цикл, поки залишок довжини більший за 0
{                                                           // Початок блоку коду
  bool result = false;                                      // Продовжує цикл, поки залишок довжини більший за 0
  if (this->SendCmd(F("AT+CIPSEND=%d"), ">", 1000, length)) // Продовжує цикл, поки залишок довжини більший за 0
  {                                                         // Початок блоку коду
    result = SendData(data, length);                        // Продовжує цикл, поки залишок довжини більший за 0
  } // Кінець блоку коду
  if (result)              // Продовжує цикл, поки залишок довжини більший за 0
  {                        // Початок блоку коду
    statusRead = millis(); // Продовжує цикл, поки залишок довжини більший за 0
  } // Кінець блоку коду
  return result; // Повертає результат виразу result
} // Кінець блоку коду

void EspDrvV4::WaitUntilReady() // Продовжує цикл, поки залишок довжини більший за 0
{                               // Початок блоку коду
  do                            // Початок циклу кодування довжини (виконується хоча б 1 раз, навіть для довжини 0)
  {                             // Початок блоку коду
    Loop();                     // Продовжує цикл, поки залишок довжини більший за 0
  } while (this->state != EspV4ReadState::IDLE); // Продовжує цикл, поки залишок довжини більший за 0
} // Кінець блоку коду

bool EspDrvV4::SendData(uint8_t *data, uint16_t length) // Продовжує цикл, поки залишок довжини більший за 0
{                                                       // Початок блоку коду
  WaitUntilReady();                                     // Продовжує цикл, поки залишок довжини більший за 0
  this->serial->write(data, length);                    // Продовжує цикл, поки залишок довжини більший за 0
  return WaitForTag("SEND OK", 1000);                   // Повертає результат виразу WaitForTag("SEND OK", 1000)
} // Кінець блоку коду

bool EspDrvV4::SendCmd(const __FlashStringHelper *cmd, const char *tag, unsigned long timeout, ...) // Продовжує цикл, поки залишок довжини більший за 0
{                                                                                                   // Початок блоку коду
  char cmdBuf[CMD_BUFFER_SIZE];                                                                     // Продовжує цикл, поки залишок довжини більший за 0
  va_list args;                                                                                     // Продовжує цикл, поки залишок довжини більший за 0
  va_start(args, timeout);                                                                          // Продовжує цикл, поки залишок довжини більший за 0
  vsnprintf_P(cmdBuf, CMD_BUFFER_SIZE, reinterpret_cast<const char *>(cmd), args);                  // Продовжує цикл, поки залишок довжини більший за 0
  va_end(args);                                                                                     // Продовжує цикл, поки залишок довжини більший за 0
  WaitUntilReady();                                                                                 // Продовжує цикл, поки залишок довжини більший за 0
  PRINTLN_DEBUG(cmdBuf);                                                                            // Продовжує цикл, поки залишок довжини більший за 0
  this->serial->println(cmdBuf);                                                                    // Продовжує цикл, поки залишок довжини більший за 0
  bool tagResult = WaitForTag(tag, timeout);                                                        // Продовжує цикл, поки залишок довжини більший за 0
  if (!tagResult)                                                                                   // Продовжує цикл, поки залишок довжини більший за 0
  {                                                                                                 // Початок блоку коду
    PRINTLN_ERROR(cmdBuf);                                                                          // Продовжує цикл, поки залишок довжини більший за 0
  } // Кінець блоку коду
  this->expectedTag = nullptr; // Продовжує цикл, поки залишок довжини більший за 0
  return tagResult;            // Повертає результат виразу tagResult
} // Кінець блоку коду

bool EspDrvV4::WaitForTag(const char *pTag, unsigned long timeout)       // Продовжує цикл, поки залишок довжини більший за 0
{                                                                        // Початок блоку коду
  this->expectedTag = pTag;                                              // Продовжує цикл, поки залишок довжини більший за 0
  unsigned long m = millis();                                            // Продовжує цикл, поки залишок довжини більший за 0
  unsigned long t = m;                                                   // Продовжує цикл, поки залишок довжини більший за 0
  this->tag = "";                                                        // Продовжує цикл, поки залишок довжини більший за 0
  rxSinceCmd = false;                                                    // Продовжує цикл, поки залишок довжини більший за 0
  while (strncmp(this->tag, pTag, strlen(pTag)) != 0 && t - m < timeout) // Продовжує цикл, поки залишок довжини більший за 0
  {                                                                      // Початок блоку коду
    wdt_reset();                                                         // Скидає сторожовий таймер (WDT), щоб система не перезавантажилась під час очікування
    this->Loop();                                                        // Продовжує цикл, поки залишок довжини більший за 0
    t = millis();                                                        // Продовжує цикл, поки залишок довжини більший за 0
  } // Кінець блоку коду
  bool result = strncmp(this->tag, pTag, strlen(pTag)) == 0;                                                          // Продовжує цикл, поки залишок довжини більший за 0
  if (!result)                                                                                                        // Продовжує цикл, поки залишок довжини більший за 0
  {                                                                                                                   // Початок блоку коду
    PRINT_ERROR("Expected tag ");                                                                                     // Продовжує цикл, поки залишок довжини більший за 0
    PRINT_ERROR(pTag);                                                                                                // Продовжує цикл, поки залишок довжини більший за 0
    PRINT_ERROR(" received tag ");                                                                                    // Продовжує цикл, поки залишок довжини більший за 0
    PRINTLN_ERROR(tag);                                                                                               // Продовжує цикл, поки залишок довжини більший за 0
    tagRecognitionFailCount = tagRecognitionFailCount == 255 ? tagRecognitionFailCount : tagRecognitionFailCount + 1; // Продовжує цикл, поки залишок довжини більший за 0
    ;                                                                                                                 // Продовжує цикл, поки залишок довжини більший за 0
    silentCount = rxSinceCmd ? 0 : (silentCount == 255 ? silentCount : silentCount + 1);                              // Продовжує цикл, поки залишок довжини більший за 0
    if (silentCount >= 3 && !moduleLost)                                                                              // Продовжує цикл, поки залишок довжини більший за 0
    {                                                                                                                 // Початок блоку коду
      PRINTLN_WARNING(F("Module lost"));                                                                              // Продовжує цикл, поки залишок довжини більший за 0
      moduleLost = true;                                                                                              // Продовжує цикл, поки залишок довжини більший за 0
      initialized = false;                                                                                            // Продовжує цикл, поки залишок довжини більший за 0
      timeSynced = false;                                                                                             // Продовжує цикл, поки залишок довжини більший за 0
      lastConnectionStatus = 0;                                                                                       // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
  } // Кінець блоку коду
  else                           // Продовжує цикл, поки залишок довжини більший за 0
  {                              // Початок блоку коду
    tagRecognitionFailCount = 0; // Продовжує цикл, поки залишок довжини більший за 0
    silentCount = 0;             // Продовжує цикл, поки залишок довжини більший за 0
  } // Кінець блоку коду
  this->tag = ""; // Продовжує цикл, поки залишок довжини більший за 0
  return result;  // Повертає результат виразу result
} // Кінець блоку коду

void EspDrvV4::TagReceived(const char *pTag) // Продовжує цикл, поки залишок довжини більший за 0
{                                            // Початок блоку коду
  this->tag = pTag;                          // Продовжує цикл, поки залишок довжини більший за 0
  this->expectedTag = nullptr;               // Продовжує цикл, поки залишок довжини більший за 0
} // Кінець блоку коду

void EspDrvV4::GetStatus(bool force) // Продовжує цикл, поки залишок довжини більший за 0
{                                    // Початок блоку коду
  /*
  2 - GOT IP - může dojít k výpadku WiFi  // Продовжує цикл, поки залишок довжини більший за 0
  3 - TCP Connect - může dojít k výpadku tcp  // Продовжує цикл, поки залишок довжини більший за 0
  4 - TCP not conected  // Продовжує цикл, поки залишок довжини більший за 0
  5 - wifi not connected  // Продовжує цикл, поки залишок довжини більший за 0
  */
  if (moduleLost && !force) // Продовжує цикл, поки залишок довжини більший за 0
  {                         // Початок блоку коду
    return;                 // Достроково виходить із поточної функції
  } // Кінець блоку коду
  if (millis() - statusRead < 1000 && !force && lastConnectionStatus != 5 && lastConnectionStatus != 0) // Продовжує цикл, поки залишок довжини більший за 0
  {                                                                                                     // Початок блоку коду
    return;                                                                                             // Достроково виходить із поточної функції
  } // Кінець блоку коду

  this->SendCmd(F("AT+CIPSTATUS"), "OK", 1000); // Продовжує цикл, поки залишок довжини більший за 0
  statusFound = false;                          // Продовжує цикл, поки залишок довжини більший за 0
  if (this->state == EspV4ReadState::STATUS)    // Продовжує цикл, поки залишок довжини більший за 0
  {                                             // Початок блоку коду
    this->state = EspV4ReadState::IDLE;         // Продовжує цикл, поки залишок довжини більший за 0
  } // Кінець блоку коду
  statusRead = millis(); // Продовжує цикл, поки залишок довжини більший за 0
} // Кінець блоку коду

int EspDrvV4::GetConnectionStatus()  // Продовжує цикл, поки залишок довжини більший за 0
{                                    // Початок блоку коду
  return GetConnectionStatus(false); // Повертає результат виразу GetConnectionStatus(false)
} // Кінець блоку коду
int EspDrvV4::GetConnectionStatus(bool force) // Продовжує цикл, поки залишок довжини більший за 0
{                                             // Початок блоку коду
  GetStatus(force);                           // Продовжує цикл, поки залишок довжини більший за 0
  if (!initialized)                           // Продовжує цикл, поки залишок довжини більший за 0
  {                                           // Початок блоку коду
    return WL_DISCONNECTED;                   // Повертає результат виразу WL_DISCONNECTED
  } // Кінець блоку коду
  if (lastConnectionStatus == 2 || lastConnectionStatus == 3 || lastConnectionStatus == 4) // Продовжує цикл, поки залишок довжини більший за 0
  {                                                                                        // Початок блоку коду
    return WL_CONNECTED;                                                                   // Повертає результат виразу WL_CONNECTED
  } // Кінець блоку коду
  else if (lastConnectionStatus == 0 || lastConnectionStatus == 5) // Продовжує цикл, поки залишок довжини більший за 0
  {                                                                // Початок блоку коду
    return WL_DISCONNECTED;                                        // Повертає результат виразу WL_DISCONNECTED
  } // Кінець блоку коду
  return WL_IDLE_STATUS; // Повертає результат виразу WL_IDLE_STATUS
} // Кінець блоку коду

uint8_t EspDrvV4::GetClientStatus() // Продовжує цикл, поки залишок довжини більший за 0
{                                   // Початок блоку коду
  return GetClientStatus(false);    // Повертає результат виразу GetClientStatus(false)
} // Кінець блоку коду
uint8_t EspDrvV4::GetClientStatus(bool force) // Продовжує цикл, поки залишок довжини більший за 0
{                                             // Початок блоку коду
  GetStatus(force);                           // Продовжує цикл, поки залишок довжини більший за 0
  if (lastConnectionStatus == 3)              // Продовжує цикл, поки залишок довжини більший за 0
  {                                           // Початок блоку коду
    return CL_CONNECTED;                      // Повертає результат виразу CL_CONNECTED
  } // Кінець блоку коду
  return CL_DISCONNECTED; // Повертає результат виразу CL_DISCONNECTED
} // Кінець блоку коду

void EspDrvV4::Disconnect()                 // Продовжує цикл, поки залишок довжини більший за 0
{                                           // Початок блоку коду
  this->SendCmd(F("AT+CWQAP"), "OK", 1000); // Продовжує цикл, поки залишок довжини більший за 0
  GetConnectionStatus(true);                // Продовжує цикл, поки залишок довжини більший за 0
} // Кінець блоку коду

void EspDrvV4::Close() // Продовжує цикл, поки залишок довжини більший за 0
{                      // Початок блоку коду
  if (inClose)         // Продовжує цикл, поки залишок довжини більший за 0
  {                    // Початок блоку коду
    return;            // Достроково виходить із поточної функції
  } // Кінець блоку коду
  inClose = true;                              // Продовжує цикл, поки залишок довжини більший за 0
  this->SendCmd(F("AT+CIPCLOSE"), "OK", 1000); // Продовжує цикл, поки залишок довжини більший за 0
  GetConnectionStatus(true);                   // Продовжує цикл, поки залишок довжини більший за 0
  inClose = false;                             // Продовжує цикл, поки залишок довжини більший за 0
} // Кінець блоку коду

void EspDrvV4::Reset() // Продовжує цикл, поки залишок довжини більший за 0
{                      // Початок блоку коду
  InitModule(10000);   // Продовжує цикл, поки залишок довжини більший за 0
} // Кінець блоку коду

uint8_t EspDrvV4::GetMemAllocFailCount() // Продовжує цикл, поки залишок довжини більший за 0
{                                        // Початок блоку коду
  return this->memAllocFailCount;        // Повертає результат виразу this->memAllocFailCount
} // Кінець блоку коду

uint8_t EspDrvV4::GetTagRecognitionFailCount() // Продовжує цикл, поки залишок довжини більший за 0
{                                              // Початок блоку коду
  return this->tagRecognitionFailCount;        // Повертає результат виразу this->tagRecognitionFailCount
} // Кінець блоку коду

int8_t EspDrvV4::GetRssi()                   // Продовжує цикл, поки залишок довжини більший за 0
{                                            // Початок блоку коду
  cwjapFound = false;                        // Продовжує цикл, поки залишок довжини більший за 0
  this->SendCmd(F("AT+CWJAP?"), "OK", 1000); // Продовжує цикл, поки залишок довжини більший за 0
  if (this->state == EspV4ReadState::CWJAP)  // Продовжує цикл, поки залишок довжини більший за 0
  {                                          // Початок блоку коду
    this->state = EspV4ReadState::IDLE;      // Продовжує цикл, поки залишок довжини більший за 0
  } // Кінець блоку коду
  return lastRssi; // Повертає результат виразу lastRssi
} // Кінець блоку коду
