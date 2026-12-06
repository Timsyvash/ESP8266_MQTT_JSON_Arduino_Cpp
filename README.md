# ESP8266_MQTT_JSON_Arduino_Cpp

Прошивка на **Arduino / C++** для плати **Wemos D1 mini (ESP8266)**, яка підключається до локальної Wi-Fi мережі та MQTT-брокера **Mosquitto**, публікує стан і телеметрію у форматі JSON, а також підписана на вхідні команди керування.

---

## Можливості

* Публікація статусу пристрою (`online` / `offline` через Last Will and Testament) у топік `d1-mini/status`.
* Періодична відправка JSON-телеметрії у топік `d1-mini/telemetry` (`device`, `ip`, `rssi`, `free_heap`, `heap_frag`, `uptime_ms`).
* Підписка на топік `d1-mini/cmd` для прийому та виконання команд (наприклад, `ping`, `reboot` або власних команд).
* Автоматичне перепідключення до Wi-Fi та MQTT-брокера при втраті зв'язку.

---

## Формат MQTT-повідомлень

### 1. Статус пристрою (`d1-mini/status`)
* **Payload:** `online` (при підключенні) або `offline` (LWT при обриві з'єднання).
* **QoS:** `1`, `retain: true`.

### 2. Телеметрія (`d1-mini/telemetry`)
Приклад JSON-пакета:

```json
{
  "device": "d1-mini",
  "ip": "192.168.0.103",
  "rssi": -66,
  "free_heap": 49776,
  "heap_frag": 2,
  "uptime_ms": 275800
}
