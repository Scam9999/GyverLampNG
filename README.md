# GyverLamp NG

Новая модульная прошивка для лампы GyverLamp (ESP8266, матрица до 16×16).
Веб-интерфейс: `docs/ui.png`.

![Веб-интерфейс](docs/ui.png)

## Об оригинале

Проект не является самостоятельной разработкой: лампа GyverLamp и её оригинальная
прошивка созданы [AlexGyver](https://github.com/AlexGyver). Этот репозиторий —
независимая переработка прошивки (NG) для той же аппаратной платформы
(ESP8266 + матрица WS2812B). Идея, аппаратная часть и оригинальный код
принадлежат автору GyverLamp; данная прошивка не является официальной версией
проекта.

- Оригинальный репозиторий: [github.com/AlexGyver/GyverLamp](https://github.com/AlexGyver/GyverLamp)

## Железо

| Параметр | Значение |
|---|---|
| Плата | NodeMCU / ESP8266, 4 МБ flash |
| Матрица | по умолчанию 11×10 = 110 LED, зигзаг; в web до 16×16 |
| Подключение | по умолчанию левый верхний угол, лента вниз |
| Порядок цветов | GRB |
| Данные LED | GPIO2 (D4) |
| Кнопка TTP223 | GPIO4 (D2), активный высокий |
| Лимит тока | по умолчанию 2000 мА, настраивается |

Пины и значения по умолчанию — в `include/Config.h`. Ширина, высота, тип
(зигзаг/параллельная), угол подключения и направление ленты хранятся в
настройках и меняются в карточке «Матрица» без перезагрузки.

## Сборка и прошивка

PlatformIO 6.x, платформа `espressif8266@4.2.1` (Arduino core 3.1.2),
FastLED 3.10.x, PubSubClient 2.8, ArduinoJson 7.4.x.

```powershell
# из корня проекта (здесь лежит platformio.ini)

# сборка
pio run

# первая прошивка по COM3
pio run -t upload --upload-port COM3

# OTA через ArduinoOTA (IP или mDNS-имя)
pio run -e nodemcuv2_ota -t upload --upload-port gyverlamp.local
```

Готовый файл для web OTA: `GyverLampNG_2.2.0.bin` (лежит в папке проекта).

Если в настройках задан пароль OTA, раскомментируйте в `platformio.ini`:

```ini
upload_flags = --auth=ВАШ_ПАРОЛЬ
```

HTTP OTA: откройте `http://gyverlamp.local/`, карточка «Обновление прошивки (OTA)»,
выберите `.bin` и нажмите «Загрузить прошивку».

### Бэкап и восстановление

```powershell
# полный дамп 4 МБ
esptool --port COM3 --baud 460800 read-flash 0 0x400000 backup/flash_backup.bin

# восстановление
esptool --port COM3 --baud 460800 write-flash 0x0 backup/flash_backup.bin
```

## Первый запуск и Wi-Fi

При старте прошивка пытается использовать Wi-Fi, сохранённый ESP8266 SDK
(обычно он переживает перепрошивку). Если подключиться не удалось, через
~20 секунд поднимается точка доступа:

- SSID: `GyverLamp`
- пароль: `12345678`
- адрес: `http://192.168.4.1/`

Сеть можно сменить в карточке «Wi-Fi» веб-интерфейса. mDNS-имя задаётся в
карточке «Устройство» (по умолчанию `gyverlamp`, адрес `http://gyverlamp.local`).

## API

| Метод | Путь | Назначение |
|---|---|---|
| GET | `/api/state` | полное состояние в JSON |
| GET | `/api/effects` | список эффектов |
| GET | `/api/scan?start=1` | запуск async-сканирования Wi-Fi |
| GET | `/api/scan` | результаты сканирования (`scanning`/`nets`) |
| GET/POST | `/api/set` | `on`, `toggle`, `effect`, `brightness`, `speed`, `scale`, `r/g/b`, `color`, `current_limit` |
| POST | `/api/matrix` | `width`, `height`, `type`, `angle`, `direction` |
| POST | `/api/wifi` | `ssid`, `password` (пусто — оставить текущий) |
| POST | `/api/mqtt` | `enabled`, `host`, `port`, `user`, `pass`, `device`, `discovery` |
| POST | `/api/system` | `hostname`, `current_limit`, `ota_pass`, `ota_clear` |
| POST | `/api/reboot` | перезагрузка |
| POST | `/api/reset` | сброс настроек |
| POST | `/api/test` | тест матрицы 5 секунд |
| GET/POST | `/update` | страница/приём OTA-файла |

Для JSON-ответа на `/api/set` передавайте заголовок `X-Requested-With: fetch`
(так делает веб-интерфейс). Без него сервер отвечает редиректом на `/`.

## MQTT и Home Assistant

Настройки брокера — в карточке «MQTT» веб-интерфейса. TLS не поддерживается,
рекомендуется локальный брокер на 1883.

База: `gyverlamp/<device_id>` (по умолчанию `gyverlamp-<chipid>`).

| Топик | Направление | Payload |
|---|---|---|
| `~/availability` | out | `online` / `offline` (LWT, retain) |
| `~/state` | out | JSON: `state`, `brightness`, `color`, `color_mode`, `effect` |
| `~/set` | in | JSON: `state`, `brightness`, `color`, `effect` |
| `~/speed/state`, `~/speed/set` | out/in | 0..255, больше = быстрее |
| `~/scale/state`, `~/scale/set` | out/in | 0..100 |
| `~/current_limit/state`, `~/current_limit/set` | out/in | 0..6000 мА |
| `~/rssi`, `~/uptime`, `~/version` | out | диагностика |

Home Assistant discovery (retain): `homeassistant/light/<id>/config` (schema json),
`homeassistant/number/<id>_speed|_scale|_limit/config`,
`homeassistant/sensor/<id>_rssi|_uptime|_version/config`.

При команде цвета лампа переключается на режим «Цвет»; если в том же JSON
передан `effect`, явно выбранный эффект имеет приоритет.

После перехода с v1.6 в брокере могут остаться retained-топики старой схемы
(`homeassistant/light/ESP-<chipid>/...`). Их стоит удалить, иначе Home Assistant
будет показывать старые недоступные сущности рядом с новыми `gyverlamp/<id>/...`.

## Настройки

Одна версионируемая структура в EEPROM 512 байт (`Settings::Data`, magic +
schema version). Текущая схема — v2: при первом запуске новой прошивки старые
значения скорости автоматически инвертируются (`new = 255 - old`), чтобы
сохранить привычную скорость, и добавляются параметры матрицы.
Запись с задержкой 2 секунды, чтобы не изнашивать flash при движении ползунков.
Сброс — кнопкой «Сбросить настройки» или через API.
Смена hostname/пароля OTA требует перезагрузки; матрица применяется сразу.

## Как добавить эффект

1. Объявите класс в `src/led/effects/Effects.h` (`id()`, `name()`, `update()`,
   при необходимости `reset()` и `frameInterval()`).
2. Реализуйте его в отдельном `.cpp` в `src/led/effects/`.
3. Добавьте экземпляр и указатель в массив `kEffects[]` в
   `src/led/EffectRegistry.cpp`.
4. Увеличьте `Settings::kEffectCount` и `Settings::kSchemaVersion`
   (`src/core/Settings.h`) — структура настроек изменилась, старые настройки
   будут сброшены.
5. Соберите и прошейте. Эффект автоматически появится в web-UI и в HA
   `effect_list`.

## Ограничения

- HTTP OTA-страница без авторизации (рассчитана на локальную сеть);
  ArduinoOTA можно защитить паролем.
- MQTT без TLS.
- Для 4 МБ flash используется раскладка `eagle.flash.4m1m.ld`.
- Максимальная матрица — 16×16 (256 LED); FastLED резервирует буфер на максимум,
  неиспользуемые LED остаются чёрными.
