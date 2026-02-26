# Security Policy

Если вы нашли уязвимость:

- **Не** создавайте публичный issue с эксплуатационными деталями.
- Создайте [Private Security Advisory](https://github.com/basbit/led_control_device/security/advisories/new) или откройте issue без деталей эксплуатации.

Поскольку проект работает с BLE и не хранит пользовательские данные, типичные классы проблем:
- утечки permission/лишние permissions
- некорректная обработка BLE состояния/фона
- возможность несанкционированного управления устройством в радиусе BLE (если включена реклама без пароля)

---

## English

If you find a vulnerability: do **not** open a public issue with exploit details. Use [Private Security Advisory](https://github.com/basbit/led_control_device/security/advisories/new) or open an issue without exploit details. This project uses BLE and does not store user data; typical issues include permission leaks, BLE state handling, and unauthorized control within BLE range.
