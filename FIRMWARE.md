# Прошивка (ESP32-C3 / Arduino)

Файл прошивки: [`drum_led.ino`](./drum_led.ino)

## Требования

- Arduino IDE или PlatformIO
- ESP32 Arduino Core (тестировалось на 3.x)
- Библиотека: Adafruit NeoPixel
- Плата: ESP32-C3 (например ESP32-C3 MINI)

## BLE протокол

- **Device name**: `LED Strip Controller`
- **Service UUID**: `4fafc201-1fb5-459e-8fcc-c5c9c331914b`
- **Characteristics**:
  - MODE: `beb5483e-36e1-4688-b7f5-ea07361b26a8` — строка с числом режима
  - COLOR: `beb5483e-36e1-4688-b7f5-ea07361b26a9` — `r,g,b` или `r1,g1,b1,r2,g2,b2`
  - SPEED: `beb5483e-36e1-4688-b7f5-ea07361b26aa` — `1..1000`
  - BRIGHTNESS: `beb5483e-36e1-4688-b7f5-ea07361b26ab` — `0..255`

## Пины (важно)

Пины задаются в начале `drum_led.ino`:

- `LED_PIN_1`, `LED_PIN_2` — данные на 2 ленты
- `MIC_DIGITAL_PIN` — цифровой вход от микрофона/датчика удара
- `BUTTON_PIN` — кнопка переключения режима

Примечание: на некоторых платах ESP32 GPIO1 используется как UART TX (Serial). Если вы заняли этот пин под ленту — Serial‑логи могут быть недоступны.

## Прошивка

1. Выберите плату ESP32 (соответствующую вашему железу).
2. Подключите питание ленты, общую землю с ESP32.
3. Залейте `drum_led.ino`.

