# Contributing

Спасибо за вклад.

## Общие правила

- Пиши изменения небольшими, логичными коммитами.
- Не добавляй секреты (ключи, токены, keystore, provisioning profiles) в репозиторий.
- Для изменений BLE протокола: обновляй и прошивку (`drum_led.ino`), и приложение (`LEDControlApp/`), и документацию.

## Приложение

Мобильное приложение для управления — в отдельном репозитории (led_control_app).

## Стиль кода

- JS/TS: `yarn lint` в `LEDControlApp/`.
- В прошивке: избегаем `delay()` в горячих путях, предпочитаем `millis()`.

## Pull Request

- В описании: что меняется и как протестировано.
- Для UI: скриншоты/видео приветствуются.

---

## English

Thanks for contributing. Keep changes in small, logical commits. Do not add secrets (keys, tokens, keystore, provisioning profiles). For BLE protocol changes, update firmware, app (separate repo: led_control_app), and docs. Code style: JS/TS — `yarn lint` in app repo; firmware — avoid `delay()` in hot paths, prefer `millis()`. In PRs describe what changed and how it was tested; screenshots/video welcome for UI.
