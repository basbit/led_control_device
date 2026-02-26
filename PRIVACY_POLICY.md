# Политика конфиденциальности (Privacy Policy)

Дата вступления в силу: 2026-02-10

Приложение: **LED Control** (далее — «Приложение»)

## Коротко

- Приложение **не требует регистрации**.
- Приложение **не собирает и не передаёт** персональные данные разработчику.
- Приложение использует **Bluetooth Low Energy (BLE)** исключительно для подключения к вашему устройству‑контроллеру и отправки команд (режим/цвет/яркость/скорость).

## Какие данные мы собираем

Мы **не собираем**:
- имя, email, телефон
- геолокацию (координаты)
- контакты/фото/файлы
- аналитические события/краши (если вы сами не добавите SDK)

## Bluetooth и разрешения

### Android

На Android для BLE‑сканирования/подключения могут запрашиваться разрешения:
- `BLUETOOTH_SCAN`, `BLUETOOTH_CONNECT`
- на версиях Android до 12 (API < 31) некоторые BLE реализации требуют разрешение **Location** (`ACCESS_FINE_LOCATION`) для сканирования. Приложение не получает координаты и не использует геолокацию, это требование платформы/стека BLE.

### iOS

На iOS приложение запрашивает доступ к Bluetooth для подключения к устройству.

## Кому передаются данные

Никому. Приложение общается только с BLE‑устройством рядом с вами.

## Хранение данных

Приложение может хранить локальные настройки (выбранный режим/цвет/яркость/скорость) на устройстве пользователя (если это добавлено в код). Эти данные не отправляются разработчику.

## Контакты

Если вы хотите задать вопрос по конфиденциальности или запросить удаление локальных данных, создайте issue в репозитории проекта.

---

## English — Privacy Policy

Effective: 2026-02-10. App: **LED Control**.

**Summary:** No sign-up. We do not collect or transmit personal data. BLE is used only to connect to your controller and send commands (mode/color/brightness/speed).

**Data we collect:** None — no name, email, phone, location, contacts, photos, files, or analytics (unless you add an SDK yourself).

**Bluetooth:** Android may request BLUETOOTH_SCAN, BLUETOOTH_CONNECT; on API < 31, Location may be required for scanning — we do not use coordinates. iOS requests Bluetooth access.

**Sharing:** We do not share data. Local settings may be stored on device and are not sent to us.

**Contact:** Open an issue in the project repository for privacy questions or to request deletion of local data.
