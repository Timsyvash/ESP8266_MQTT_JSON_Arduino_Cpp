#ifndef __ESPDRVV4_H // Захист від повторного включення заголовка: якщо ще не визначено __ESPDRVV4_H
#define __ESPDRVV4_H // Визначає константу/макрос __ESPDRVV4_H

#define CMD_BUFFER_SIZE 200     // Визначає константу/макрос CMD_BUFFER_SIZE зі значенням 200
#define PER_BYTE_BUDGET_MS 50UL // Визначає константу/макрос PER_BYTE_BUDGET_MS зі значенням 50UL

#include <Arduino.h> // Підключає заголовок/бібліотеку <Arduino.h>
#include "IEspDrv.h" // Підключає заголовок/бібліотеку "IEspDrv.h"

enum class EspV4ReadState // Оголошує перелік станів скінченного автомата читання даних у EspDrvV4
{                         // Початок блоку коду
  IDLE = 0,               // Продовжує цикл, поки залишок довжини більший за 0
  DATA_LENGTH,            // Продовжує цикл, поки залишок довжини більший за 0
  DATA,                   // Продовжує цикл, поки залишок довжини більший за 0
  STATUS,                 // Продовжує цикл, поки залишок довжини більший за 0
  BUSY,                   // Продовжує цикл, поки залишок довжини більший за 0
  CWJAP                   // Продовжує цикл, поки залишок довжини більший за 0
}; // Кінець оголошення типу/структури/класу

class EspDrvV4 : public IEspDrv                    // Оголошує клас драйвера EspDrvV4, що наслідує інтерфейс IEspDrv
{                                                  // Початок блоку коду
private:                                           // Початок секції приватних членів класу
  Stream *serial;                                  // Продовжує цикл, поки залишок довжини більший за 0
  unsigned char ringBuffer[16] = {};               // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t ringBufferLength = 16;                   // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t ringBufferTail = 0;                      // Продовжує цикл, поки залишок довжини більший за 0
  EspV4ReadState state = EspV4ReadState::IDLE;     // Продовжує цикл, поки залишок довжини більший за 0
  EspV4ReadState lastState = EspV4ReadState::IDLE; // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t *receivedDataBuffer = nullptr;           // Продовжує цикл, поки залишок довжини більший за 0
  uint16_t receivedDataBufferSize = 0;             // Продовжує цикл, поки залишок довжини більший за 0
  uint16_t receivedDataLength = 0;                 // Продовжує цикл, поки залишок довжини більший за 0
  uint16_t dataRead = 0;                           // Продовжує цикл, поки залишок довжини більший за 0
  uint16_t maxAllowedDataLength = 512;             // Продовжує цикл, поки залишок довжини більший за 0
  bool ignoreReceivedData = false;                 // Продовжує цикл, поки залишок довжини більший за 0
  bool closeRequested = false;                     // Продовжує цикл, поки залишок довжини більший за 0
  bool inClose = false;                            // Продовжує цикл, поки залишок довжини більший за 0
  unsigned long interByteTimeoutMs = 1000;         // Продовжує цикл, поки залишок довжини більший за 0
  unsigned long fixedTimeoutReserveMs = 1000;      // Продовжує цикл, поки залишок довжини більший за 0
  unsigned long dataStartedMillis = 0;             // Продовжує цикл, поки залишок довжини більший за 0
  const char *tag = "";                            // Продовжує цикл, поки залишок довжини більший за 0
  unsigned long startDataReadMillis = 0;           // Продовжує цикл, поки залишок довжини більший за 0
  unsigned long statusRead = 0;                    // Продовжує цикл, поки залишок довжини більший за 0
  int lastConnectionStatus = 0;                    // Продовжує цикл, поки залишок довжини більший за 0
  unsigned long statusTimer = 0;                   // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t statusCounter = 0;                       // Продовжує цикл, поки залишок довжини більший за 0
  const char *expectedTag = nullptr;               // Продовжує цикл, поки залишок довжини більший за 0
  bool statusFound = false;                        // Продовжує цикл, поки залишок довжини більший за 0
  unsigned long busyTimeout = 0;                   // Продовжує цикл, поки залишок довжини більший за 0
  unsigned long busyTime = 0;                      // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t busyTryCount = 0;                        // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t memAllocFailCount = 0;                   // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t tagRecognitionFailCount = 0;             // Продовжує цикл, поки залишок довжини більший за 0
  int8_t lastRssi = 0;                             // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t cwjapCommaCount = 0;                     // Продовжує цикл, поки залишок довжини більший за 0
  int16_t cwjapRssiAcc = 0;                        // Продовжує цикл, поки залишок довжини більший за 0
  bool cwjapRssiNeg = false;                       // Продовжує цикл, поки залишок довжини більший за 0
  bool cwjapInQuotes = false;                      // Продовжує цикл, поки залишок довжини більший за 0
  bool cwjapFound = false;                         // Продовжує цикл, поки залишок довжини більший за 0
  bool secure = false;                             // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t sslAuthMode = 2;                         // Продовжує цикл, поки залишок довжини більший за 0
  const char *sntpServer = nullptr;                // Продовжує цикл, поки залишок довжини більший за 0
  int8_t sntpTimezone = 0;                         // Продовжує цикл, поки залишок довжини більший за 0
  bool initialized = false;                        // Продовжує цикл, поки залишок довжини більший за 0
  bool timeSynced = false;                         // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t lineLength = 0;                          // Продовжує цикл, поки залишок довжини більший за 0
  bool rxSinceCmd = false;                         // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t silentCount = 0;                         // Продовжує цикл, поки залишок довжини більший за 0
  bool moduleLost = false;                         // Продовжує цикл, поки залишок довжини більший за 0

  bool WaitForModule(unsigned long timeout);                                                 // Продовжує цикл, поки залишок довжини більший за 0
  void InitModule(unsigned long waitTimeout);                                                // Продовжує цикл, поки залишок довжини більший за 0
  bool SyncTime();                                                                           // Продовжує цикл, поки залишок довжини більший за 0
  bool SendData(uint8_t *data, uint16_t length);                                             // Продовжує цикл, поки залишок довжини більший за 0
  bool SendCmd(const __FlashStringHelper *cmd, const char *tag, unsigned long timeout, ...); // Продовжує цикл, поки залишок довжини більший за 0
  void TagReceived(const char *pTag);                                                        // Продовжує цикл, поки залишок довжини більший за 0
  bool WaitForTag(const char *pTag, unsigned long timeout);                                  // Продовжує цикл, поки залишок довжини більший за 0
  void GetStatus(bool force);                                                                // Продовжує цикл, поки залишок довжини більший за 0
  int GetConnectionStatus(bool force);                                                       // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t GetClientStatus(bool force);                                                       // Продовжує цикл, поки залишок довжини більший за 0
  int CompareRingBuffer(const char *input);                                                  // Продовжує цикл, поки залишок довжини більший за 0
  void ResetBuffer(uint8_t *buffer, uint16_t length);                                        // Продовжує цикл, поки залишок довжини більший за 0
  void CheckTimeout();                                                                       // Продовжує цикл, поки залишок довжини більший за 0
  void WaitUntilReady();                                                                     // Продовжує цикл, поки залишок довжини більший за 0

public:                                                        // Початок секції публічних членів класу
  EspDrvV4(Stream *serial);                                    // Продовжує цикл, поки залишок довжини більший за 0
  ~EspDrvV4();                                                 // Продовжує цикл, поки залишок довжини більший за 0
  void Init(uint8_t receivedBufferSize,                        // Продовжує цикл, поки залишок довжини більший за 0
            uint16_t maxAllowedDataLength = 512,               // Продовжує цикл, поки залишок довжини більший за 0
            unsigned long interByteTimeoutMs = 1000,           // Продовжує цикл, поки залишок довжини більший за 0
            unsigned long fixedTimeoutReserveMs = 1000);       // Продовжує цикл, поки залишок довжини більший за 0
  void SetSecure(bool enabled, uint8_t authMode = 2);          // Продовжує цикл, поки залишок довжини більший за 0
  void SetTimeSource(const char *server, int8_t timezone = 0); // Продовжує цикл, поки залишок довжини більший за 0
  bool SetTime(unsigned long unixTime);                        // Продовжує цикл, поки залишок довжини більший за 0
  int Connect(const char *ssid, const char *password);         // Продовжує цикл, поки залишок довжини більший за 0
  int TCPConnect(const char *url, int port) override;          // Продовжує цикл, поки залишок довжини більший за 0
  void Disconnect();                                           // Продовжує цикл, поки залишок довжини більший за 0
  bool Write(uint8_t *data, uint16_t length) override;         // Продовжує цикл, поки залишок довжини більший за 0
  void Loop() override;                                        // Продовжує цикл, поки залишок довжини більший за 0
  int GetConnectionStatus();                                   // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t GetClientStatus() override;                          // Продовжує цикл, поки залишок довжини більший за 0
  void Close() override;                                       // Продовжує цикл, поки залишок довжини більший за 0
  void Reset();                                                // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t GetMemAllocFailCount();                              // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t GetTagRecognitionFailCount();                        // Продовжує цикл, поки залишок довжини більший за 0
  int8_t GetRssi();                                            // Продовжує цикл, поки залишок довжини більший за 0

  void (*DataTimeout)() = nullptr;                // Продовжує цикл, поки залишок довжини більший за 0
  void (*DataIgnored)(uint16_t length) = nullptr; // Продовжує цикл, поки залишок довжини більший за 0
  void (*OnBusy)(uint8_t count) = nullptr;        // Продовжує цикл, поки залишок довжини більший за 0
}; // Кінець оголошення типу/структури/класу
#endif // Завершує умовний блок препроцесора
