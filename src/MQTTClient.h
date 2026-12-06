#ifndef __MQTTCLIENT_H // Захист від повторного включення заголовка: якщо ще не визначено __MQTTCLIENT_H
#define __MQTTCLIENT_H // Визначає константу/макрос __MQTTCLIENT_H

#include "IEspDrv.h" // Підключає заголовок/бібліотеку "IEspDrv.h"

#define MQTT_VERSION_3_1 3   // Визначає константу/макрос MQTT_VERSION_3_1 зі значенням 3
#define MQTT_VERSION_3_1_1 4 // Визначає константу/макрос MQTT_VERSION_3_1_1 зі значенням 4

// MQTT_VERSION : Pick the version
// #define MQTT_VERSION MQTT_VERSION_3_1
#ifndef MQTT_VERSION                    // Захист від повторного включення заголовка: якщо ще не визначено MQTT_VERSION
#define MQTT_VERSION MQTT_VERSION_3_1_1 // Визначає константу/макрос MQTT_VERSION зі значенням MQTT_VERSION_3_1_1
#endif                                  // Завершує умовний блок препроцесора

#ifndef MQTT_KEEPALIVE    // Захист від повторного включення заголовка: якщо ще не визначено MQTT_KEEPALIVE
#define MQTT_KEEPALIVE 15 // Визначає константу/макрос MQTT_KEEPALIVE зі значенням 15
#endif                    // Завершує умовний блок препроцесора

#define MQTT_MAX_HEADER_SIZE 5 // Визначає константу/макрос MQTT_MAX_HEADER_SIZE зі значенням 5

#define CHECK_STRING_LENGTH(l, s)                              \
  if (l + 2 + strnlen(s, this->bufferSize) > this->bufferSize) \
  {                                                            \
    return false;                                              \
  } // Макрос-функція CHECK_STRING_LENGTH(l,s) для заданої дії

#define MQTTCONNECT 1 << 4      // Client request to connect to Server  // Визначає константу/макрос MQTTCONNECT зі значенням 1 << 4  // Client request to connect to Server
#define MQTTCONNACK 2 << 4      // Connect Acknowledgment  // Визначає константу/макрос MQTTCONNACK зі значенням 2 << 4  // Connect Acknowledgment
#define MQTTPUBLISH 3 << 4      // Publish message  // Визначає константу/макрос MQTTPUBLISH зі значенням 3 << 4  // Publish message
#define MQTTPUBACK 4 << 4       // Publish Acknowledgment  // Визначає константу/макрос MQTTPUBACK зі значенням 4 << 4  // Publish Acknowledgment
#define MQTTPUBREC 5 << 4       // Publish Received (assured delivery part 1)  // Визначає константу/макрос MQTTPUBREC зі значенням 5 << 4  // Publish Received (assured delivery part 1)
#define MQTTPUBREL 6 << 4       // Publish Release (assured delivery part 2)  // Визначає константу/макрос MQTTPUBREL зі значенням 6 << 4  // Publish Release (assured delivery part 2)
#define MQTTPUBCOMP 7 << 4      // Publish Complete (assured delivery part 3)  // Визначає константу/макрос MQTTPUBCOMP зі значенням 7 << 4  // Publish Complete (assured delivery part 3)
#define MQTTSUBSCRIBE 8 << 4    // Client Subscribe request  // Визначає константу/макрос MQTTSUBSCRIBE зі значенням 8 << 4  // Client Subscribe request
#define MQTTSUBACK 9 << 4       // Subscribe Acknowledgment  // Визначає константу/макрос MQTTSUBACK зі значенням 9 << 4  // Subscribe Acknowledgment
#define MQTTUNSUBSCRIBE 10 << 4 // Client Unsubscribe request  // Визначає константу/макрос MQTTUNSUBSCRIBE зі значенням 10 << 4 // Client Unsubscribe request
#define MQTTUNSUBACK 11 << 4    // Unsubscribe Acknowledgment  // Визначає константу/макрос MQTTUNSUBACK зі значенням 11 << 4 // Unsubscribe Acknowledgment
#define MQTTPINGREQ 12 << 4     // PING Request  // Визначає константу/макрос MQTTPINGREQ зі значенням 12 << 4 // PING Request
#define MQTTPINGRESP 13 << 4    // PING Response  // Визначає константу/макрос MQTTPINGRESP зі значенням 13 << 4 // PING Response
#define MQTTDISCONNECT 14 << 4  // Client is Disconnecting  // Визначає константу/макрос MQTTDISCONNECT зі значенням 14 << 4 // Client is Disconnecting
#define MQTTReserved 15 << 4    // Reserved  // Визначає константу/макрос MQTTReserved зі значенням 15 << 4 // Reserved

#define MQTTQOS0 (0 << 1) // Визначає константу/макрос MQTTQOS0 зі значенням (0 << 1)
#define MQTTQOS1 (1 << 1) // Визначає константу/макрос MQTTQOS1 зі значенням (1 << 1)
#define MQTTQOS2 (2 << 1) // Визначає константу/макрос MQTTQOS2 зі значенням (2 << 1)

#if MQTT_VERSION == MQTT_VERSION_3_1     // Продовжує цикл, поки залишок довжини більший за 0
#define MQTT_HEADER_VERSION_LENGTH 9     // Визначає константу/макрос MQTT_HEADER_VERSION_LENGTH зі значенням 9
#elif MQTT_VERSION == MQTT_VERSION_3_1_1 // Альтернативна умова препроцесора: MQTT_VERSION == MQTT_VERSION_3_1_1
#define MQTT_HEADER_VERSION_LENGTH 7     // Визначає константу/макрос MQTT_HEADER_VERSION_LENGTH зі значенням 7
#endif                                   // Завершує умовний блок препроцесора

struct MQTTConnectData     // Структура параметрів підключення до MQTT-брокера (адреса, порт, облікові дані, LWT, keepAlive)
{                          // Початок блоку коду
  const char *url;         // Продовжує цикл, поки залишок довжини більший за 0
  uint16_t port;           // Продовжує цикл, поки залишок довжини більший за 0
  const char *id;          // Продовжує цикл, поки залишок довжини більший за 0
  const char *user;        // Продовжує цикл, поки залишок довжини більший за 0
  const char *pass;        // Продовжує цикл, поки залишок довжини більший за 0
  const char *willTopic;   // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t willQos;         // Продовжує цикл, поки залишок довжини більший за 0
  boolean willRetain;      // Продовжує цикл, поки залишок довжини більший за 0
  const char *willMessage; // Продовжує цикл, поки залишок довжини більший за 0
  boolean cleanSession;    // Продовжує цикл, поки залишок довжини більший за 0
  uint16_t keepAlive;      // Продовжує цикл, поки залишок довжини більший за 0
}; // Кінець оголошення типу/структури/класу

class MQTTClient                     // Оголошує клас клієнта протоколу MQTT поверх інтерфейсу IEspDrv
{                                    // Початок блоку коду
private:                             // Початок секції приватних членів класу
  IEspDrv *client;                   // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t *buffer;                   // Продовжує цикл, поки залишок довжини більший за 0
  uint16_t bufferSize = 256;         // Продовжує цикл, поки залишок довжини більший за 0
  uint16_t keepAlive = 30;           // Продовжує цикл, поки залишок довжини більший за 0
  unsigned long lastOutActivity = 0; // Продовжує цикл, поки залишок довжини більший за 0
  unsigned long pingSentAt = 0;      // Продовжує цикл, поки залишок довжини більший за 0
  bool pingOutstanding = false;      // Продовжує цикл, поки залишок довжини більший за 0
  uint32_t nextMsgId = 0;            // Продовжує цикл, поки залишок довжини більший за 0
  // Trampolína pro C ukazatel na funkci v IEspDrv - přesměruje na HandleData
  // instance drzené v globálu v MQTTClient.cpp.
  static void DataReceived(uint8_t *data, int length);                         // Продовжує цикл, поки залишок довжини більший за 0
  void HandleData(uint8_t *data, int length);                                  // Продовжує цикл, поки залишок довжини більший за 0
  bool Login(const MQTTConnectData &mQTTConnectData);                          // Продовжує цикл, поки залишок довжини більший за 0
  uint16_t WriteString(const char *string, uint8_t *buf, uint16_t pos);        // Продовжує цикл, поки залишок довжини більший за 0
  bool Write(uint8_t header, uint8_t *buf, uint16_t length);                   // Продовжує цикл, поки залишок довжини більший за 0
  size_t BuildHeader(uint8_t header, uint8_t *buf, uint16_t length);           // Продовжує цикл, поки залишок довжини більший за 0
  void (*callback)(char *topic, uint8_t *payload, uint16_t plength) = nullptr; // Продовжує цикл, поки залишок довжини більший за 0
  void (*connected)() = nullptr;                                               // Продовжує цикл, поки залишок довжини більший за 0
  bool isConnected = false;                                                    // Продовжує цикл, поки залишок довжини більший за 0
  bool suback = false;                                                         // Продовжує цикл, поки залишок довжини більший за 0
  bool connack = false;                                                        // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t connackCode = 0xFF;                                                  // Продовжує цикл, поки залишок довжини більший за 0
  uint16_t *qosBufferPacketIds = nullptr;                                      // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t qosBufferHead = 0;                                                   // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t qosBufferTail = 0;                                                   // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t qosBufferCount = 0;                                                  // Продовжує цикл, поки залишок довжини більший за 0
  bool fullQoSBuffer = false;                                                  // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t qosBufferLength = 16;                                                // Продовжує цикл, поки залишок довжини більший за 0

  void sendPubAck(uint16_t packetId); // Продовжує цикл, поки залишок довжини більший за 0

public:                                                                                                                             // Початок секції публічних членів класу
  MQTTClient(IEspDrv *espDriver, void (*callback)(char *topic, uint8_t *payload, uint16_t plength), uint8_t pQosBufferLength = 16); // Продовжує цикл, поки залишок довжини більший за 0
  bool Connect(const MQTTConnectData &mQTTConnectData);                                                                             // Продовжує цикл, поки залишок довжини більший за 0
  void Disconnect();                                                                                                                // Продовжує цикл, поки залишок довжини більший за 0
  bool Subscribe(const char *topic);                                                                                                // Продовжує цикл, поки залишок довжини більший за 0
  bool Subscribe(const char *topic, uint8_t qos);                                                                                   // Продовжує цикл, поки залишок довжини більший за 0
  bool Publish(const char *topic, const char *payload);                                                                             // Продовжує цикл, поки залишок довжини більший за 0
  bool Publish(const char *topic, const char *payload, boolean retained);                                                           // Продовжує цикл, поки залишок довжини більший за 0
  bool Publish(const char *topic, const uint8_t *payload, unsigned int plength);                                                    // Продовжує цикл, поки залишок довжини більший за 0
  bool Publish(const char *topic, const uint8_t *payload, unsigned int plength, boolean retained);                                  // Продовжує цикл, поки залишок довжини більший за 0
  bool Loop();                                                                                                                      // Продовжує цикл, поки залишок довжини більший за 0
  bool IsConnected();                                                                                                               // Продовжує цикл, поки залишок довжини більший за 0
  // Navratovy kod z posledniho CONNACK podle MQTT 3.1.1 (0 = prijato,
  // 4 = spatne jmeno nebo heslo, 5 = neautorizovano). 0xFF = zadny CONNACK.
  uint8_t GetLastConnackCode(); // Продовжує цикл, поки залишок довжини більший за 0
}; // Кінець оголошення типу/структури/класу

#endif // Завершує умовний блок препроцесора
