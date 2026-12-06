#ifndef __IESPDRV_H // Захист від повторного включення заголовка: якщо ще не визначено __IESPDRV_H
#define __IESPDRV_H // Визначає константу/макрос __IESPDRV_H

#include <Arduino.h> // Підключає заголовок/бібліотеку <Arduino.h>

#define WL_DISCONNECTED 0 // Визначає константу/макрос WL_DISCONNECTED зі значенням 0
#define WL_CONNECTED 1    // Визначає константу/макрос WL_CONNECTED зі значенням 1
#define WL_IDLE_STATUS -1 // Визначає константу/макрос WL_IDLE_STATUS зі значенням -1

#define CL_DISCONNECTED 0 // Визначає константу/макрос CL_DISCONNECTED зі значенням 0
#define CL_CONNECTED 1    // Визначає константу/макрос CL_CONNECTED зі значенням 1

class IEspDrv                                             // Оголошує абстрактний інтерфейс транспортного шару для роботи з ESP
{                                                         // Початок блоку коду
public:                                                   // Початок секції публічних членів класу
  virtual bool Write(uint8_t *data, uint16_t length) = 0; // Продовжує цикл, поки залишок довжини більший за 0
  virtual void Loop() = 0;                                // Продовжує цикл, поки залишок довжини більший за 0
  virtual uint8_t GetClientStatus() = 0;                  // Продовжує цикл, поки залишок довжини більший за 0
  virtual int TCPConnect(const char *url, int port) = 0;  // Продовжує цикл, поки залишок довжини більший за 0
  virtual void Close() = 0;                               // Продовжує цикл, поки залишок довжини більший за 0

  void (*DataReceived)(uint8_t *buffer, int length) = nullptr; // Продовжує цикл, поки залишок довжини більший за 0

protected:              // Початок секції захищених членів класу
  ~IEspDrv() = default; // Продовжує цикл, поки залишок довжини більший за 0
}; // Кінець оголошення типу/структури/класу
#endif // Завершує умовний блок препроцесора
