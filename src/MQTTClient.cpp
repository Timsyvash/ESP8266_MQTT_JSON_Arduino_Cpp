#include "MQTTClient.h"          // Підключає заголовок/бібліотеку "MQTTClient.h"
#if defined(ARDUINO_ARCH_AVR)    // Умовна компіляція: перевіряє, чи зібрано проєкт під платформу ARDUINO_ARCH_AVR
#include <avr/wdt.h>             // Підключає заголовок/бібліотеку <avr/wdt.h>
#define FEED_WDT() wdt_reset()   // Макрос-функція FEED_WDT() для заданої дії
#elif defined(ESP8266)           // Альтернативна умова компіляції для платформи ESP8266
#include <ESP.h>                 // Підключає заголовок/бібліотеку <ESP.h>
#define FEED_WDT() ESP.wdtFeed() // Макрос-функція FEED_WDT() для заданої дії
#else                            // Гілка «інакше» для умовного блоку
#define FEED_WDT() ((void)0)     // Макрос-функція FEED_WDT() для заданої дії
#endif                           // Завершує умовний блок препроцесора

MQTTClient *mqttClientInstance = nullptr; // Глобальний вказівник на активний екземпляр MQTTClient (початкове значення nullptr)

unsigned long last_time_client_loop = 0; // Мітка часу (мс) останнього виклику циклу клієнта під час підписки

void MQTTClient::DataReceived(uint8_t *data, int length) // Статичний колбек, який отримує сирі байти від драйвера та передає їх екземпляру клієнта
{                                                        // Початок блоку коду
  if (mqttClientInstance != nullptr)                     // Продовжує цикл, поки залишок довжини більший за 0
  {                                                      // Початок блоку коду
    mqttClientInstance->HandleData(data, length);        // Продовжує цикл, поки залишок довжини більший за 0
  } // Кінець блоку коду
} // Кінець блоку коду

void MQTTClient::HandleData(uint8_t *data, int length) // Розбирає вхідний MQTT-пакет за типом у старшому ніблі першого байта
{                                                      // Початок блоку коду
  switch (data[0] & 0xF0)                              // Визначає тип MQTT-пакета (маскує молодші 4 біти прапорців першого байта)
  {                                                    // Початок блоку коду
  case MQTTSUBACK:                                     // Обробляє відповідь брокера SUBACK на запит підписки
    suback = true;                                     // Піднімає прапорець отримання підтвердження підписки SUBACK
    break;                                             // Перериває поточний цикл або гілку switch
  case MQTTCONNACK:                                    // Обробляє відповідь брокера CONNACK на запит підключення CONNECT
    connack = true;                                    // Піднімає прапорець отримання відповіді CONNACK від брокера
    // CONNACK = 0x20 0x02 <session present> <return code>
    connackCode = length >= 4 ? data[3] : 0xFF; // Зберігає код повернення з 4-го байта CONNACK (0 — успіх) або 0xFF при неповному пакеті
    break;                                      // Перериває поточний цикл або гілку switch
  case MQTTPINGRESP:                            // Обробляє відповідь брокера PINGRESP на запит підтримки з'єднання PINGREQ
    pingOutstanding = false;                    // Позначає, що очікуваний PINGRESP отримано і з'єднання відповідає
    break;                                      // Перериває поточний цикл або гілку switch
  case MQTTPUBLISH:                             // Розбирає вхідне повідомлення PUBLISH (заголовок, топік, QoS, ідентифікатор пакета та корисне навантаження)
  {                                             // Початок блоку коду
    // Přeskočení VLQ Remaining Length (1-4 bajty podle MQTT 3.1.1).
    // Hodnotu samotnou nepotřebujeme - délku payloadu derivujeme
    // z length - payloadOffset níže.
    uint8_t lenBytes = 0;                          // Лічильник байтів поля Remaining Length (змінної довжини за стандартом MQTT)
    uint8_t idx = 1;                               // Поточний індекс у буфері після 1-го байта фіксованого заголовка
    while (true)                                   // Цикл зчитування байтів Remaining Length до байта зі старшим бітом 0
    {                                              // Початок блоку коду
      if (idx >= (uint8_t)length || lenBytes >= 4) // Перевіряє вихід за межі буфера або перевищення 4 байтів Remaining Length
      {                                            // Початок блоку коду
        return;                                    // Достроково виходить із поточної функції
      } // Кінець блоку коду
      uint8_t b = data[idx++]; // Зчитує наступний байт Remaining Length і зсуває індекс уперед
      lenBytes++;              // Збільшує кількість прочитаних байтів поля довжини
      if ((b & 0x80) == 0)     // Якщо старший біт дорівнює 0, поле Remaining Length завершено
      {                        // Початок блоку коду
        break;                 // Перериває поточний цикл або гілку switch
      } // Кінець блоку коду
    } // Кінець блоку коду

    uint8_t varHeaderStart = 1 + lenBytes;     // Обчислює позицію початку змінного заголовка (після фіксованого заголовка та довжини)
    if (varHeaderStart + 2 > (uint16_t)length) // Перевіряє, чи вистачає байтів у буфері для зчитування довжини топіка (2 байти)
    {                                          // Початок блоку коду
      return;                                  // Достроково виходить із поточної функції
    } // Кінець блоку коду
    uint16_t topicLen = (data[varHeaderStart] << 8) | data[varHeaderStart + 1]; // Складає 16-бітну довжину рядка топіка з двох байтів (big-endian)
    if ((uint32_t)varHeaderStart + 2 + topicLen > (uint32_t)length)             // Перевіряє, чи весь рядок топіка вміщується у прийнятий пакет
    {                                                                           // Початок блоку коду
      return;                                                                   // Достроково виходить із поточної функції
    } // Кінець блоку коду

    memmove(data + varHeaderStart + 1, data + varHeaderStart + 2, topicLen); // Зсуває символи топіка на 1 байт ліворуч, щоб звільнити місце під завершальний '\0'
    data[varHeaderStart + 1 + topicLen] = '\0';                              // Додає нульовий термінатор у кінець рядка топіка для безпечної роботи як із C-рядком
    char *topic = (char *)(data + varHeaderStart + 1);                       // Отримує вказівник на рядок назви топіка всередині буфера

    uint8_t qos = (data[0] >> 1) & 0x03;                    // Виділяє рівень якості обслуговування (QoS 0..2) з бітів 1–2 першого байта
    uint16_t payloadOffset = varHeaderStart + 2 + topicLen; // Обчислює зміщення початку корисного навантаження (payload) після топіка

    if (qos > 0)                                // Для QoS 1 або QoS 2 у пакеті присутній 2-байтовий Packet Identifier
    {                                           // Початок блоку коду
      if (payloadOffset + 2 > (uint16_t)length) // Перевіряє наявність 2 байтів ідентифікатора пакета для QoS > 0
      {                                         // Початок блоку коду
        return;                                 // Достроково виходить із поточної функції
      } // Кінець блоку коду
      uint16_t packetId = (data[payloadOffset] << 8) | data[payloadOffset + 1]; // Зчитує 16-бітний Packet Identifier повідомлення з QoS > 0
      if (qosBufferHead == qosBufferTail && qosBufferCount != 0)                // Перевіряє, чи заповнений кільцевий буфер пакетів для відправки PUBACK
      {                                                                         // Початок блоку коду
        fullQoSBuffer = true;                                                   // Фіксує переповнення буфера ідентифікаторів QoS
        return;                                                                 // Достроково виходить із поточної функції
      } // Кінець блоку коду
      qosBufferPacketIds[qosBufferHead] = packetId;          // Записує Packet Identifier у буфер для подальшого надсилання PUBACK у Loop()
      qosBufferHead = (qosBufferHead + 1) % qosBufferLength; // Просуває індекс запису кільцевого буфера QoS по колу
      qosBufferCount++;                                      // Збільшує кількість пакетів, що очікують на відправку PUBACK
      payloadOffset += 2;                                    // Зсуває початок payload за 2 байти Packet Identifier
    } // Кінець блоку коду

    uint8_t *payload = data + payloadOffset;                // Встановлює вказівник на початок корисного навантаження повідомлення
    uint16_t payloadLen = (uint16_t)length - payloadOffset; // Обчислює довжину корисного навантаження в байтах

    if (callback != nullptr)                // Перевіряє, чи задано функцію зворотного виклику для отриманих повідомлень
    {                                       // Початок блоку коду
      callback(topic, payload, payloadLen); // Викликає користувацький колбек із топіком, даними та їхньою довжиною
    } // Кінець блоку коду
  } // Кінець блоку коду
  break; // Перериває поточний цикл або гілку switch
  } // Кінець блоку коду
} // Кінець блоку коду

MQTTClient::MQTTClient(IEspDrv *espDriver, void (*callback)(char *topic, uint8_t *payload, uint16_t plength), uint8_t pQosBufferLength) // Продовжує цикл, поки залишок довжини більший за 0
{                                                                                                                                       // Початок блоку коду
  this->client = espDriver;                                                                                                             // Зберігає вказівник на драйвер транспорту IEspDrv
  mqttClientInstance = this;                                                                                                            // Зберігає поточний екземпляр MQTTClient у глобальному вказівнику для статичного колбеку
  this->client->DataReceived = &DataReceived;                                                                                           // Реєструє статичну функцію DataReceived як обробник вхідних даних драйвера
  this->buffer = new uint8_t[bufferSize];                                                                                               // Динамічно виділяє буфер у пам'яті для формування MQTT-пакетів
  this->callback = callback;                                                                                                            // Зберігає вказівник на користувацький колбек обробки отриманих повідомлень
  fullQoSBuffer = false;                                                                                                                // Скидає прапорець переповнення буфера пакетів QoS 1
  qosBufferHead = qosBufferTail = 0;                                                                                                    // Обнуляє вказівники голови та хвоста кільцевого буфера QoS 1
  qosBufferCount = 0;                                                                                                                   // Обнуляє лічильник непідтверджених пакетів у буфері QoS 1
  qosBufferPacketIds = new uint16_t[pQosBufferLength];                                                                                  // Виділяє масив ідентифікаторів пакетів (Packet ID) для підтверджень PUBACK
  qosBufferLength = pQosBufferLength;                                                                                                   // Зберігає максимальну місткість буфера ідентифікаторів QoS 1
} // Кінець блоку коду

bool MQTTClient::Connect(const MQTTConnectData &mqttConnectData)       // Відкриває TCP-з'єднання через драйвер і виконує MQTT-авторизацію (CONNECT/CONNACK)
{                                                                      // Початок блоку коду
  this->client->TCPConnect(mqttConnectData.url, mqttConnectData.port); // Ініціює TCP/SSL-підключення до брокера за адресою та портом
  this->keepAlive = mqttConnectData.keepAlive;                         // Зберігає інтервал keepAlive (у секундах) для контролю активності з'єднання
  fullQoSBuffer = false;                                               // Скидає прапорець переповнення буфера пакетів QoS 1
  qosBufferHead = qosBufferTail = 0;                                   // Обнуляє вказівники голови та хвоста кільцевого буфера QoS 1
  qosBufferCount = 0;                                                  // Обнуляє лічильник непідтверджених пакетів у буфері QoS 1
  nextMsgId = 0;                                                       // Скидає лічильник ідентифікаторів повідомлень перед новою сесією
  pingOutstanding = false;                                             // Позначає, що очікуваний PINGRESP отримано і з'єднання відповідає
  pingSentAt = 0;                                                      // Обнуляє час відправки останнього PINGREQ
  lastOutActivity = millis();                                          // Оновлює час останньої вихідної активності в мілісекундах
  return this->Login(mqttConnectData);                                 // Повертає результат виразу this->Login(mqttConnectData)
} // Кінець блоку коду

bool MQTTClient::Login(const MQTTConnectData &mqttConnectData)                                                      // Формує та відправляє пакет MQTT CONNECT (протокол, прапори, keepAlive, Client ID, LWT, логін/пароль)
{                                                                                                                   // Початок блоку коду
#if MQTT_VERSION == MQTT_VERSION_3_1                                                                                // Продовжує цикл, поки залишок довжини більший за 0
  const uint8_t MQTT_HEADER[MQTT_HEADER_VERSION_LENGTH] = {0x00, 0x06, 'M', 'Q', 'I', 's', 'd', 'p', MQTT_VERSION}; // Визначає заголовок ідентифікатора протоколу та версії для обраної версії MQTT
#elif MQTT_VERSION == MQTT_VERSION_3_1_1                                                                            // Альтернативна умова препроцесора: MQTT_VERSION == MQTT_VERSION_3_1_1
  const uint8_t MQTT_HEADER[MQTT_HEADER_VERSION_LENGTH] = {0x00, 0x04, 'M', 'Q', 'T', 'T', MQTT_VERSION}; // Визначає заголовок ідентифікатора протоколу та версії для обраної версії MQTT
#endif                                                                                                              // Завершує умовний блок препроцесора
  uint16_t length = MQTT_MAX_HEADER_SIZE;                                                                           // Починає заповнення буфера після резерву під фіксований заголовок і Remaining Length
  for (uint8_t j = 0; j < MQTT_HEADER_VERSION_LENGTH; j++)                                                          // Копіює назву та версію протоколу MQTT у буфер збирання пакета
  {                                                                                                                 // Початок блоку коду
    this->buffer[length++] = MQTT_HEADER[j];                                                                        // Записує черговий байт заголовка протоколу та збільшує довжину даних
  } // Кінець блоку коду

  uint8_t v;                                                                       // Змінна для формування байта прапорців підключення (Connect Flags)
  if (mqttConnectData.willTopic)                                                   // Перевіряє, чи налаштовано Last Will and Testament (повідомлення при обриві зв'язку)
  {                                                                                // Початок блоку коду
    v = 0x04 | (mqttConnectData.willQos << 3) | (mqttConnectData.willRetain << 5); // Встановлює біт Will Flag (0x04), рівень Will QoS та прапор Will Retain
  } // Кінець блоку коду
  else        // Продовжує цикл, поки залишок довжини більший за 0
  {           // Початок блоку коду
    v = 0x00; // Початкове нульове значення прапорців підключення
  } // Кінець блоку коду
  if (mqttConnectData.cleanSession) // Перевіряє прапорець чистої сесії (Clean Session)
  {                                 // Початок блоку коду
    v = v | 0x02;                   // Встановлює біт Clean Session (0x02) у прапорцях CONNECT
  } // Кінець блоку коду

  if (mqttConnectData.user != NULL)   // Перевіряє наявність імені користувача для автентифікації на брокері
  {                                   // Початок блоку коду
    v = v | 0x80;                     // Встановлює біт User Name Flag (0x80) у прапорцях CONNECT
    if (mqttConnectData.pass != NULL) // Перевіряє наявність пароля для автентифікації на брокері
    {                                 // Початок блоку коду
      v = v | (0x80 >> 1);            // Встановлює біт Password Flag (0x40) у прапорцях CONNECT
    } // Кінець блоку коду
  } // Кінець блоку коду
  this->buffer[length++] = v; // Записує сформований байт Connect Flags у пакет CONNECT

  this->buffer[length++] = ((this->keepAlive) >> 8);   // Записує старший байт інтервалу Keep Alive
  this->buffer[length++] = ((this->keepAlive) & 0xFF); // Записує молодший байт інтервалу Keep Alive

  CHECK_STRING_LENGTH(length, mqttConnectData.id)                            // Перевіряє, чи вистачить місця в буфері для рядка Client ID
  length = WriteString(mqttConnectData.id, this->buffer, length);            // Записує Client ID у форматі «2 байти довжини + символи» та оновлює довжину
  if (mqttConnectData.willTopic)                                             // Перевіряє, чи налаштовано Last Will and Testament (повідомлення при обриві зв'язку)
  {                                                                          // Початок блоку коду
    CHECK_STRING_LENGTH(length, mqttConnectData.willTopic)                   // Перевіряє, чи вистачить місця в буфері для топіка заповіту (Will Topic)
    length = WriteString(mqttConnectData.willTopic, this->buffer, length);   // Записує Will Topic у пакет CONNECT
    CHECK_STRING_LENGTH(length, mqttConnectData.willMessage)                 // Перевіряє, чи вистачить місця в буфері для тексту заповіту (Will Message)
    length = WriteString(mqttConnectData.willMessage, this->buffer, length); // Записує Will Message у пакет CONNECT
  } // Кінець блоку коду

  if (mqttConnectData.user != NULL)                                     // Перевіряє наявність імені користувача для автентифікації на брокері
  {                                                                     // Початок блоку коду
    CHECK_STRING_LENGTH(length, mqttConnectData.user)                   // Перевіряє, чи вистачить місця в буфері для імені користувача
    length = WriteString(mqttConnectData.user, this->buffer, length);   // Записує ім'я користувача у пакет CONNECT
    if (mqttConnectData.pass != NULL)                                   // Перевіряє наявність пароля для автентифікації на брокері
    {                                                                   // Початок блоку коду
      CHECK_STRING_LENGTH(length, mqttConnectData.pass)                 // Перевіряє, чи вистачить місця в буфері для пароля
      length = WriteString(mqttConnectData.pass, this->buffer, length); // Записує пароль у пакет CONNECT
    } // Кінець блоку коду
  } // Кінець блоку коду
  // Reset PRED odeslanim: Write() blokuje a uvnitr vola Loop(), takze CONNACK
  // muze dorazit jeste behem nej. Nulovani az potom by priznak zahodilo a
  // cekaci smycka by marne vytocila celych 10 s.
  isConnected = false;                                             // Позначає клієнт як непідключений перед перевіркою результату авторизації
  connack = false;                                                 // Скидає ознаку отримання CONNACK перед відправкою CONNECT
  connackCode = 0xFF;                                              // Встановлює початковий «невизначений» код CONNACK (0xFF)
  Write(MQTTCONNECT, this->buffer, length - MQTT_MAX_HEADER_SIZE); // Формує фіксований заголовок і відправляє пакет CONNECT через драйвер
  unsigned long t = millis();                                      // Фіксує початковий час очікування відповіді від брокера
  while (!connack && millis() - t < 10000)                         // Очікує CONNACK до 10 секунд, підтримуючи watchdog і обробляючи вхідні дані
  {                                                                // Початок блоку коду
    wdt_reset();                                                   // Скидає сторожовий таймер (WDT), щоб система не перезавантажилась під час очікування
    client->Loop();                                                // Запускає цикл обробки вхідних/вихідних подій драйвера ESP
  } // Кінець блоку коду
  if (!connack || connackCode != 0) // Якщо CONNACK не прийшов або код помилки не нульовий — сесія не встановлена
  {                                 // Початок блоку коду
    // MQTT-3.2.2-5: po CONNACK s nenulovym navratovym kodem musi klient
    // zavrit spojeni. Totez delame pri uplne chybejicim CONNACK - otevreny
    // socket jeste neznamena navazanou MQTT session.
    isConnected = false; // Позначає клієнт як непідключений перед перевіркою результату авторизації
    client->Close();     // Закриває TCP-з'єднання через драйвер
    return false;        // Повертає результат виразу false
  } // Кінець блоку коду
  isConnected = client->GetClientStatus() == CL_CONNECTED; // Перевіряє актуальний стан клієнтського сокета після авторизації
  return isConnected;                                      // Повертає результат виразу isConnected
} // Кінець блоку коду

uint8_t MQTTClient::GetLastConnackCode() // Повертає код відповіді з останнього отриманого пакета CONNACK
{                                        // Початок блоку коду
  return connackCode;                    // Повертає результат виразу connackCode
} // Кінець блоку коду

uint16_t MQTTClient::WriteString(const char *string, uint8_t *buf, uint16_t pos) // Записує C-рядок у буфер із префіксом довжини (2 байти, big-endian) і повертає нову позицію
{                                                                                // Початок блоку коду
  const char *idp = string;                                                      // Вказівник для посимвольного читання вхідного рядка
  uint16_t i = 0;                                                                // Лічильник довжини рядка в байтах
  pos += 2;                                                                      // Резервує 2 байти під запис довжини рядка перед самим текстом
  while (*idp)                                                                   // Копіює символи рядка до завершального нульового байта
  {                                                                              // Початок блоку коду
    buf[pos++] = *idp++;                                                         // Записує символ у буфер і зсуває обидва вказівники
    i++;                                                                         // Збільшує підраховану довжину рядка на 1 байт
  } // Кінець блоку коду
  buf[pos - i - 2] = (i >> 8);   // Записує старший байт довжини рядка у зарезервований заголовок рядка
  buf[pos - i - 1] = (i & 0xFF); // Записує молодший байт довжини рядка у зарезервований заголовок рядка
  return pos;                    // Повертає результат виразу pos
} // Кінець блоку коду

bool MQTTClient::Subscribe(const char *topic) // Перевантажений метод підписки на топік зі значенням QoS = 0 за замовчуванням
{                                             // Початок блоку коду
  return Subscribe(topic, 0);                 // Повертає результат виразу Subscribe(topic, 0)
} // Кінець блоку коду

bool MQTTClient::Subscribe(const char *topic, uint8_t qos) // Відправляє пакет SUBSCRIBE на брокер і чекає на підтвердження SUBACK
{                                                          // Початок блоку коду
  if (!isConnected)                                        // Перевіряє, чи активне з'єднання з брокером
  {                                                        // Початок блоку коду
    return false;                                          // Повертає результат виразу false
  } // Кінець блоку коду
  if (topic == 0) // Відхиляє підписку, якщо передано нульовий вказівник замість топіка
  {               // Початок блоку коду
    return false; // Повертає результат виразу false
  } // Кінець блоку коду
  if (qos > 1)    // Перевіряє, що запрошений QoS не перевищує підтримуваний рівень (0 або 1)
  {               // Початок блоку коду
    return false; // Повертає результат виразу false
  } // Кінець блоку коду
  size_t topicLength = strnlen(topic, this->bufferSize); // Визначає безпечну довжину назви топіка (не більше розміру буфера)
  if (this->bufferSize < 9 + topicLength)                // Перевіряє, чи вистачить місця у внутрішньому буфері для пакета SUBSCRIBE
  {                                                      // Початок блоку коду
    return false;                                        // Повертає результат виразу false
  } // Кінець блоку коду
  suback = false;                         // Скидає ознаку отримання SUBACK перед відправкою запиту підписки
  uint16_t length = MQTT_MAX_HEADER_SIZE; // Починає заповнення буфера після резерву під фіксований заголовок і Remaining Length
  nextMsgId++;                            // Генерує наступний ідентифікатор повідомлення (Packet ID)
  if (nextMsgId == 0)                     // Уникає значення 0 для Packet ID (за стандартом MQTT воно заборонене для SUBSCRIBE)
  {                                       // Початок блоку коду
    nextMsgId = 1;                        // Встановлює Packet ID = 1 після переповнення лічильника
  } // Кінець блоку коду
  this->buffer[length++] = (nextMsgId >> 8);                                    // Записує старший байт Packet ID у пакет SUBSCRIBE
  this->buffer[length++] = (nextMsgId & 0xFF);                                  // Записує молодший байт Packet ID у пакет SUBSCRIBE
  length = WriteString((char *)topic, this->buffer, length);                    // Записує назву топіка підписки у пакет SUBSCRIBE
  this->buffer[length++] = qos;                                                 // Додає байт запитуваного QoS у кінець корисної частини SUBSCRIBE
  Write(MQTTSUBSCRIBE | MQTTQOS1, this->buffer, length - MQTT_MAX_HEADER_SIZE); // Відправляє сформований пакет SUBSCRIBE (з фіксованим бітом QoS 1 згідно зі стандартом)
  unsigned long t = millis();                                                   // Фіксує початковий час очікування відповіді від брокера
  while (!suback && millis() - t < 3000)                                        // Очікує SUBACK до 3 секунд, викликаючи цикл обробки драйвера
  {                                                                             // Початок блоку коду
    client->Loop();                                                             // Запускає цикл обробки вхідних/вихідних подій драйвера ESP
  } // Кінець блоку коду
  if (millis() - last_time_client_loop >= 200) // Обмежує частоту додаткового виклику client->Loop() не частіше ніж раз на 200 мс
  {                                            // Початок блоку коду
    last_time_client_loop = millis();          // Оновлює час останнього циклу клієнта
    client->Loop();                            // Запускає цикл обробки вхідних/вихідних подій драйвера ESP
  } // Кінець блоку коду

  return suback; // Повертає результат виразу suback
} // Кінець блоку коду

bool MQTTClient::Publish(const char *topic, const char *payload)                                            // Публікує текстове повідомлення (C-рядок) у топік без прапора retain
{                                                                                                           // Початок блоку коду
  return Publish(topic, (const uint8_t *)payload, payload ? strnlen(payload, this->bufferSize) : 0, false); // Повертає результат виразу Publish(topic, (const uint8_t *)payload, payload ? strnlen(payload, this->bufferSize) : 0, false)
} // Кінець блоку коду

bool MQTTClient::Publish(const char *topic, const char *payload, boolean retained)                             // Публікує текстове повідомлення у топік із заданим прапором retain
{                                                                                                              // Початок блоку коду
  return Publish(topic, (const uint8_t *)payload, payload ? strnlen(payload, this->bufferSize) : 0, retained); // Повертає результат виразу Publish(topic, (const uint8_t *)payload, payload ? strnlen(payload, this->bufferSize) : 0, retained)
} // Кінець блоку коду

bool MQTTClient::Publish(const char *topic, const uint8_t *payload, unsigned int plength) // Публікує бінарний буфер заданої довжини у топік без retain
{                                                                                         // Початок блоку коду
  return Publish(topic, payload, plength, false);                                         // Повертає результат виразу Publish(topic, payload, plength, false)
} // Кінець блоку коду

bool MQTTClient::Publish(const char *topic, const uint8_t *payload, unsigned int plength, boolean retained) // Збирає та відправляє пакет MQTT PUBLISH з топіком, даними та прапором retain
{                                                                                                           // Початок блоку коду
  if (!isConnected)                                                                                         // Перевіряє, чи активне з'єднання з брокером
  {                                                                                                         // Початок блоку коду
    Serial.println("Not connected");                                                                        // Виводить у послідовний порт повідомлення про відсутність з'єднання
    return false;                                                                                           // Повертає результат виразу false
  } // Кінець блоку коду
  if (this->bufferSize < MQTT_MAX_HEADER_SIZE + 2 + strnlen(topic, this->bufferSize) + plength) // Перевіряє, чи поміститься заголовок, топік і payload у буфері клієнта
  {                                                                                             // Початок блоку коду
    Serial.println("Small buffer size");                                                        // Повідомляє у Serial, що повідомлення не вміщується у внутрішній буфер
    return false;                                                                               // Повертає результат виразу false
  } // Кінець блоку коду
  // Leave room in the buffer for header and variable length field
  uint16_t length = MQTT_MAX_HEADER_SIZE;            // Починає заповнення буфера після резерву під фіксований заголовок і Remaining Length
  length = WriteString(topic, this->buffer, length); // Записує топік публікації у буфер пакета PUBLISH

  // Add payload
  uint16_t i;                            // Лічильник байтів корисного навантаження при копіюванні в буфер
  for (i = 0; i < plength; i++)          // Цикл копіювання байтів payload у буфер відправки
  {                                      // Початок блоку коду
    this->buffer[length++] = payload[i]; // Копіює черговий байт даних у буфер і збільшує довжину пакета
  } // Кінець блоку коду

  // Write the header
  uint8_t header = MQTTPUBLISH; // Встановлює базовий тип пакета MQTT PUBLISH
  if (retained)                 // Перевіряє, чи потрібно закріпити повідомлення на брокері (retain)
  {                             // Початок блоку коду
    header |= 1;                // Встановлює молодший біт (RETAIN) у байті заголовка PUBLISH
  } // Кінець блоку коду
  bool result = Write(header, this->buffer, length - MQTT_MAX_HEADER_SIZE); // Додає заголовок з довжиною та відправляє готовий пакет PUBLISH
  return result;                                                            // Повертає результат виразу result
} // Кінець блоку коду

void MQTTClient::Disconnect()       // Відправляє пакет DISCONNECT (якщо підключено), закриває сокет і скидає стан
{                                   // Початок блоку коду
  if (isConnected)                  // Перевіряє, чи встановлено з'єднання перед відправкою DISCONNECT
  {                                 // Початок блоку коду
    buffer[0] = MQTTDISCONNECT;     // Записує код пакета MQTT DISCONNECT у перший байт
    buffer[1] = 0;                  // Записує нульову довжину залишку пакета DISCONNECT
    this->client->Write(buffer, 2); // Відправляє 2-байтовий пакет DISCONNECT через транспортний драйвер
    // MQTT-3.14.4-1: po odeslani DISCONNECT musi klient zavrit spojeni.
    this->client->Close(); // Закриває нижньорівневе TCP-з'єднання
  } // Кінець блоку коду
  isConnected = false;     // Позначає клієнт як непідключений перед перевіркою результату авторизації
  pingOutstanding = false; // Позначає, що очікуваний PINGRESP отримано і з'єднання відповідає
} // Кінець блоку коду

bool MQTTClient::Write(uint8_t header, uint8_t *buf, uint16_t length) // Будує змінну довжину заголовка та передає готовий MQTT-пакет у драйвер
{                                                                     // Початок блоку коду
  uint8_t hlen = BuildHeader(header, buf, length);                    // Формує фіксований заголовок і поле Remaining Length та повертає його довжину в байтах

#ifdef MQTT_MAX_TRANSFER_SIZE                                                                                   // Продовжує цикл, поки залишок довжини більший за 0
  uint8_t *writeBuf = buf + (MQTT_MAX_HEADER_SIZE - hlen);                                                      // Вказівник на початок готового пакета всередині буфера для порційної відправки
  uint16_t bytesRemaining = length + hlen;                                                                      // Match the length type  // Загальна кількість байтів заголовка та даних, які потрібно відправити
  boolean result = true;                                                                                        // Початковий стан успішності порційної відправки
  while ((bytesRemaining > 0) && result)                                                                        // Відправляє дані частинами по MQTT_MAX_TRANSFER_SIZE, доки не відправить усе або не виникне помилка
  {                                                                                                             // Початок блоку коду
    uint8_t bytesToWrite = (bytesRemaining > MQTT_MAX_TRANSFER_SIZE) ? MQTT_MAX_TRANSFER_SIZE : bytesRemaining; // Визначає розмір поточної порції даних (не більше MQTT_MAX_TRANSFER_SIZE)
    uint16_t rc = client->Write(writeBuf, bytesToWrite);                                                        // Записує поточну порцію байтів у драйвер і отримує кількість записаних байтів
    result = (rc == bytesToWrite);                                                                              // Перевіряє, чи записалися всі байти поточної порції
    bytesRemaining -= rc;                                                                                       // Зменшує лічильник байтів, що залишилося відправити
    writeBuf += rc;                                                                                             // Зсуває вказівник відправки на кількість уже записаних байтів
  } // Кінець блоку коду
  return true; // Повертає результат виразу true
#else          // Гілка «інакше» для умовного блоку
  bool result = client->Write(buf + (MQTT_MAX_HEADER_SIZE - hlen), length + hlen); // Відправляє весь сформований MQTT-пакет одним викликом драйвера
  lastOutActivity = millis();                                                      // Оновлює час останньої вихідної активності в мілісекундах
  return result;                                                                   // Повертає результат виразу result
#endif         // Завершує умовний блок препроцесора
} // Кінець блоку коду

size_t MQTTClient::BuildHeader(uint8_t header, uint8_t *buf, uint16_t length) // Кодує довжину пакета у формат VLQ (1–4 байти) і розміщує заголовок перед даними
{                                                                             // Початок блоку коду
  uint8_t lenBuf[4];                                                          // Тимчасовий масив до 4 байтів для кодування Remaining Length за стандартом MQTT
  uint8_t llen = 0;                                                           // Кількість байтів, використаних для кодування Remaining Length
  uint8_t pos = 0;                                                            // Поточний індекс у тимчасовому масиві довжини
  uint16_t len = length;                                                      // Копія довжини змінної частини пакета для покрокового ділення на 128
  do                                                                          // Початок циклу кодування довжини (виконується хоча б 1 раз, навіть для довжини 0)
  {                                                                           // Початок блоку коду
    uint8_t digit = len & 127;                                                // digit = len %128  // Бере молодші 7 бітів поточної довжини (залишок від ділення на 128)
    len >>= 7;                                                                // Ділить довжину на 128 (зсув вправо на 7 бітів); len = len / 128
    if (len > 0)                                                              // Якщо попереду ще є байти довжини, встановлює старший біт продовження (0x80)
    {                                                                         // Початок блоку коду
      digit |= 0x80;                                                          // Встановлює біт продовження (0x80) у поточному байті довжини
    } // Кінець блоку коду
    lenBuf[pos++] = digit; // Зберігає закодований байт довжини та переходить до наступної позиції
    llen++;                // Збільшує кількість байтів у полі Remaining Length
  } while (len > 0); // Продовжує цикл, поки залишок довжини більший за 0

  buf[4 - llen] = header;                             // Продовжує цикл, поки залишок довжини більший за 0
  for (int i = 0; i < llen; i++)                      // Продовжує цикл, поки залишок довжини більший за 0
  {                                                   // Початок блоку коду
    buf[MQTT_MAX_HEADER_SIZE - llen + i] = lenBuf[i]; // Продовжує цикл, поки залишок довжини більший за 0
  } // Кінець блоку коду
  return llen + 1; // Full header size is variable length bit plus the 1-byte fixed header  // Повертає результат виразу llen + 1; // Full header size is variable length bit plus the 1-byte fixed header
} // Кінець блоку коду

void MQTTClient::sendPubAck(uint16_t packetId) // Продовжує цикл, поки залишок довжини більший за 0
{                                              // Початок блоку коду
  // Pres Write(), aby se aktualizoval lastOutActivity - potvrzeni je odchozi
  // provoz a odsouva potrebu PINGREQ.
  buffer[MQTT_MAX_HEADER_SIZE] = (packetId >> 8) & 0xFF; // Продовжує цикл, поки залишок довжини більший за 0
  buffer[MQTT_MAX_HEADER_SIZE + 1] = packetId & 0xFF;    // Продовжує цикл, поки залишок довжини більший за 0
  this->Write(MQTTPUBACK, buffer, 2);                    // Продовжує цикл, поки залишок довжини більший за 0
} // Кінець блоку коду

bool MQTTClient::Loop()                                      // Продовжує цикл, поки залишок довжини більший за 0
{                                                            // Початок блоку коду
  unsigned long currentMillis = millis();                    // Продовжує цикл, поки залишок довжини більший за 0
  IsConnected();                                             // Продовжує цикл, поки залишок довжини більший за 0
  if (isConnected)                                           // Перевіряє, чи встановлено з'єднання перед відправкою DISCONNECT
  {                                                          // Початок блоку коду
    while (qosBufferHead != qosBufferTail)                   // Продовжує цикл, поки залишок довжини більший за 0
    {                                                        // Початок блоку коду
      sendPubAck(qosBufferPacketIds[qosBufferTail]);         // Продовжує цикл, поки залишок довжини більший за 0
      qosBufferTail = (qosBufferTail + 1) % qosBufferLength; // Продовжує цикл, поки залишок довжини більший за 0
      qosBufferCount--;                                      // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
    if (fullQoSBuffer)       // Продовжує цикл, поки залишок довжини більший за 0
    {                        // Початок блоку коду
      this->client->Close(); // Закриває нижньорівневе TCP-з'єднання
    } // Кінець блоку коду
  } // Кінець блоку коду
  if (keepAlive > 0 && isConnected) // Продовжує цикл, поки залишок довжини більший за 0
  {                                 // Початок блоку коду
    // PINGREQ na polovine intervalu a stejne dlouhe okno na PINGRESP znamena
    // detekci mrtveho spojeni na 1.0x keepAlive, tedy drive nez nas server
    // podle MQTT-3.1.2-24 odpoji na 1.5x.
    unsigned long pingIntervalMs = (unsigned long)keepAlive * 500UL; // Продовжує цикл, поки залишок довжини більший за 0
    if (pingOutstanding)                                             // Продовжує цикл, поки залишок довжини більший за 0
    {                                                                // Початок блоку коду
      if (currentMillis - pingSentAt >= pingIntervalMs)              // Продовжує цикл, поки залишок довжини більший за 0
      {                                                              // Початок блоку коду
        this->Disconnect();                                          // Продовжує цикл, поки залишок довжини більший за 0
        return isConnected;                                          // Повертає результат виразу isConnected
      } // Кінець блоку коду
    } // Кінець блоку коду
    else if (currentMillis - lastOutActivity >= pingIntervalMs) // Продовжує цикл, поки залишок довжини більший за 0
    {                                                           // Початок блоку коду
      pingOutstanding = true;                                   // Продовжує цикл, поки залишок довжини більший за 0
      pingSentAt = currentMillis;                               // Продовжує цикл, поки залишок довжини більший за 0
      this->Write(MQTTPINGREQ, buffer, 0);                      // Продовжує цикл, поки залишок довжини більший за 0
    } // Кінець блоку коду
  } // Кінець блоку коду
  this->client->Loop(); // Продовжує цикл, поки залишок довжини більший за 0
  return isConnected;   // Повертає результат виразу isConnected
} // Кінець блоку коду

bool MQTTClient::IsConnected()                      // Продовжує цикл, поки залишок довжини більший за 0
{                                                   // Початок блоку коду
  uint8_t status = this->client->GetClientStatus(); // Продовжує цикл, поки залишок довжини більший за 0
  isConnected = status == CL_CONNECTED;             // Продовжує цикл, поки залишок довжини більший за 0
  return isConnected;                               // Повертає результат виразу isConnected
} // Кінець блоку коду
