# LED Controller (ESP32-C3 + адресная лента) — DIY

BLE‑контроллер для адресной светодиодной ленты. Код прошивки: [`drum_led.ino`](./drum_led.ino).

## Возможности

- Переключение режимов с телефона по BLE
- Управление яркостью и скоростью
- Выбор цвета или диапазона цветов (в т.ч. для BPM)
- Переключение режимов кнопкой на устройстве

## Комплектующие (BOM)

**Контроллер:** [ESP32-C3 MINI](https://tr.aliexpress.com/item/1005006415502995.html) (AliExpress).

**Лента:** адресная типа WS2812B / WS2813 / SK6812 (NeoPixel‑совместимая), 5V, GRB, 800kHz.  
Рекомендуемая: [WS2813, White PCB, 5M 60 IP65](https://tr.aliexpress.com/item/1005006935147623.html) (AliExpress).

Дополнительно:
- Блок питания **5V** с запасом по току
- Кнопка (momentary) для переключения режимов
- Опционально: цифровой микрофон/датчик удара (пин `MIC_DIGITAL_PIN`)

Рекомендации по монтажу:
- Конденсатор 1000µF 6.3V+ между 5V и GND рядом с лентой
- Резистор 330–470Ω в разрыв линии DATA
- При длинных линиях — level shifter (например 74AHCT125)

## Питание

В худшем случае 1 LED ≈ 60mA на белом. Пример: 82 LED → ~5A. Блок питания берите с запасом.

## Пины

В начале `drum_led.ino`:
- `LED_PIN_1`, `LED_PIN_2` — DATA двух лент
- `BUTTON_PIN` — кнопка
- `MIC_DIGITAL_PIN` — цифровой вход от микрофона/датчика удара

На части плат ESP32 GPIO1 — UART TX (Serial); при использовании его под DATA логи по Serial недоступны.

## BLE протокол

- **Device name:** `LED Strip Controller`
- **Service UUID:** `4fafc201-1fb5-459e-8fcc-c5c9c331914b`
- **Characteristics:** MODE, COLOR, SPEED, BRIGHTNESS — см. [`FIRMWARE.md`](./FIRMWARE.md).

## Прошивка

1. Arduino IDE: установить ESP32 core и библиотеку Adafruit NeoPixel.
2. Открыть `drum_led.ino`, выбрать плату **ESP32C3 Dev Module** (или аналог для ESP32-C3 MINI), порт.
3. Проверить пины и количество LED в коде.
4. Загрузить прошивку.

Приложение для управления — в отдельном репозитории, использует те же BLE UUID.

## Документация

- [FIRMWARE.md](./FIRMWARE.md) — пины, UUID, прошивка
- [SECURITY.md](./SECURITY.md) — сообщение об уязвимостях
- [CONTRIBUTING.md](./CONTRIBUTING.md) — как участвовать

## Лицензия

MIT, см. [LICENSE](./LICENSE).
