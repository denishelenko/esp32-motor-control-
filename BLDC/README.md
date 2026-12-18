# BLDC — ESP32-S3 N16R8

Standalone BLDC firmware with the Fold web UI. The source was originally adapted from BK370 at bbc6a54 and the last generated-source BLDC revision was 76be2ce. The BLDC project no longer reads or generates files from another firmware directory, and does not require Git history to compile.

## First USB upload

Use one shared `secrets.local.h` in the repository root. Start from the root `secrets.example.h` if needed. The firmware and OTA uploader both read the root file. If migrating from the previous BLDC-local layout, transfer the values to the root file and keep only that copy. The file is ignored by Git.

From BLDC/:

```powershell
python usb_upload.py main_ota --port COM11 --name motor-control
```

The explicit name is saved to the BLDC-specific NVS namespace bldc-id. Later OTA builds retain the saved name unless an explicit name is configured. The default main hostname is motor-control. Use a unique hostname if another device is already online with that name.

```powershell
pio run -e main_ota
pio run -e main_ota -t upload --upload-port motor-control.local
```

The only PlatformIO profile is main_ota (home Wi-Fi). Initial USB flashing is available through usb_upload.py. The USB script retains the framework dependency check and skips OTA authentication while using esptool.

## Hardware and behavior

- ESC 4/5, central encoder A42/B41, Matek SDA8/SCL9, servo 1, LED MOSFET 40, green 39, red 2, NC limit inputs 18/21.
- Central measuring wheel 22 mm / 100 effective counts per turn, counted in software with a signed 64-bit GPIO interrupt counter. One PI speed feedback loop, one common throttle command. No independent motor RPM or wheel slip measurement.
- DShot scale: 0 = STOP, 1% = 80, 100% = 1000. Adjustable ceiling 0–100%, default 80% (DShot 814), settings reset on reboot. Change while stationary. The applied motion profile is saved in NVS and restored on boot. DShot ceiling changes, speed preset selection and physical reference marks are runtime state.
- NC limit switches disabled by default; disconnected pins are ignored. When enabled, an open loop stops and latches; automatic physical endpoint calibration is not implemented. No automatic restart.
- No maximum-speed calibration or BLDC_REFERENCE_KMH is required. Motion is enabled by default (BLDC_ENABLE_MOTION=1); an explicit local override of 0 still locks it. The PI loop uses central encoder speed in m/s, without full-throttle speed feed-forward. Existing speed presets are configured upper limits, not measured motor capability. Encoder geometry, positional marks, power/ESC readiness, watchdogs and endpoint checks remain required where applicable. Verify ESC direction and stopping distance on a restrained bench. DShot 0 requests stop, not guaranteed active braking.
- Matek INA228/238 R0002; 8.192 A software threshold. 6S voltage thresholds provisional; hardware BMS required.
- Local WebSocket UI and Main OTA retained. BLDC Remote not validated/implemented; existing pair UI compatibility is not a validated two-node system.
- `src/` and `boards/` are tracked. `.pio/`, legacy `.generated/`, local credential headers and temporary USB configuration files are ignored. Edit `src/` directly.
- [BLDC Fold preview](previews/BLDC_Fold.html) renders the firmware interface with simulated telemetry and no hardware connection.

Wi-Fi diagnostics: `pio device monitor --port COM11 --baud 115200`, then press RESET/EN. Boot reports STA/AP, SSID, connection status and disconnect reason every 5 seconds until an IP is obtained. Local BLDC ignores all fixed MAC settings by default (BLDC_ENABLE_RADIO=0), even if legacy addresses are present. ESP-NOW is opt-in via BLDC_ENABLE_RADIO=1 and requires both BLDC_MAIN_MAC and BLDC_REMOTE_MAC in bldc.local.h. Radio identity mismatch blocks operation only in that opt-in profile; network diagnostics remain available. The optional motion lock is independent of speed calibration.

The speed loop retains the PI gains. Normal automatic DShot reductions are also slew-limited when the measured speed stays close to demand. Speed limiting, output cut and emergency STOP take priority. They have not been tuned on the actual BLDC hardware. The run report records the requested speed preset, profile demand, central encoder speed and the common DShot command.

Local LED control (BLDC_ENABLE_RADIO=0): no fixed MAC or K2 dependency. Red, green and strobe switch independently via light_toggle. A manual strobe toggle overrides servo auto-strobe. Servo auto-cycle remains a separate control. Overcurrent protection still stops the ESC and servo but does not suppress LEDs. Critical battery shutdown/deep sleep still turns outputs off. Green is initialized immediately at boot.

Local manual calibration uses raw DShot 100 for the first second of applied output, then rises toward 150 over the next second and holds there. It bypasses the position-motion PI but retains the configured ceiling, encoder supervision, speed limit and physical boundary safety envelope. A protective stop requires release or a fresh command after the keepalive gap; continuous heartbeats cannot re-arm it. Radio/shared jog retains the prior PI and DShot ramp. Local reference selection applies on one click with the same stationary/fresh-state checks; shared modes retain their confirmation. The selected carriage gets repeated commands every 100 ms while held. A 500 ms jog keepalive timeout and a 30 s maximum press duration are separate stop causes. After the duration limit, a fresh press requires release or a gap in jog commands. Release, cancellation, lost pointer capture and loss of browser focus request DShot 0.

Single carriage is the default build (BLDC_ROLE=0), with no K2 handshake or fixed MAC. Confirmed loss or reversal of central feedback latches a fault and requires a fresh physical reference after a stationary reset. Automatic travel uses a continuous distance envelope down to zero with a desired 20% braking zone; the measured stopping model may require earlier braking. No post-stop creep in local mode. The first nonzero throttle command is DShot 80. Legacy fields remain inside the radio protocol. Reports expose one central encoder per BLDC carriage. Hardware braking and startup require bench verification.


## Відновлення й сумісність

- A. Неточна зупинка, перевищення струму, блокування живлення, кінцевик або тайм-аут DShot зберігають достовірну координату. Відновіть безпечні умови та скиньте блокування. Після втрати зв’язку дочекайтеся свіжої телеметрії. Потрібна нова команда руху.
- B. Після помилки читання, втрати відліків або протилежного напрямку перевірте енкодер. Після скидання позначте фізичне положення. При TrackOverrun виходи залишаються заблокованими до встановлення мітки.
- C. Для помилок RMT, зупинки задачі чи апаратного блокування ESC потрібні перевірка та перезапуск контролера.

Формат NVS зберігає байт 8 MotionTuning для CRC. У радіопакеті сумісні зміщення полів дистанції, другого відліку, частоти, швидкості та номера приводу. Для керування використовується один відлік. 64-бітні тіки доступні локально, у статусі радіоканалу передається насичене значення int32. Обидві команди ESC перевіряються на нерухомість. Експорт CSV версій 6 і 3 (спільний режим) має одну колонку dshot. У масиві pwm журналу послідовно йдуть час, номер каретки, знакова команда DShot, код помилки, фактична, задана та профільна швидкість.

## Вебінтерфейс і перевірки

Кожну зміну [WebUi.h](src/WebUi.h) та відповідного [BLDC_Fold.html](previews/BLDC_Fold.html) вносьте в одному коміті. Розмітка, CSS і код керування мають збігатися. У прев’ю транспорт замінений локальним симулятором без доступу до приводів.

`node --test BLDC/tests/web_ui.test.cjs` з кореня репозиторію перевіряє паритет та обробку координат і ручного керування зі змодельованим WebSocket. `BLDC/tests/motion_checks.cpp` містить перевірки часу наростання DShot, перерахунку відліків і меж, які виконує компілятор ESP32 під час компіляції цього файлу.

Калібрування атомарно обнуляє лічильник центрального енкодера та попередню вибірку швидкості. Абсолютна координата каретки дорівнює координаті вибраної мітки плюс переміщення за відліками. Дистанція і маркер RailWrap читають ту саму координату. Для окремого троса ліва й права мітки відповідають межам центра каретки, тобто половині довжини троса за вирахуванням половини колісної бази.

Профілі розгону та гальмування, резерв біля країв, маятник і драбинка визначають штатний рух. За виходу за фізичні межі відомої координати окремий TrackOverrun блокує обидві команди DShot навіть у стані Idle. Для зняття блокування потрібна нова підтверджена мітка на нерухомій каретці зі справним живленням, енкодером, ESC і кінцевиками. Скидання не продовжує попередню команду.

Скидання тайм-ауту DShot дозволене після того, як задача підтвердила 100 успішних пар нульових кадрів. Помилки ініціалізації, передавання або очікування завершення RMT і помилка запуску задачі вимагають перевірки та перезапуску. Захист Matek, кінцевики та зв’язок перевіряються окремо. У /logs2 наведено причину DShot і результат останньої спроби скидання.

Локальний автопрохід використовує AdaptiveTravel та спільний PI. SpeedCapGuard обмежує швидкість незалежно від профілю. Поля завершальної швидкості та сервісна корекція після зупинки лишаються для сумісних профілів, зокрема радіорежимів. Профіль main_ota читає спільний secrets.local.h у корені репозиторію.

Для кожного автопроходу в пам’яті зберігається план A–D. A і D — координати початку та цілі, B — орієнтир розгону. Ділянка B–C допускає подальший набір або утримання швидкості. У C починається спад запиту до D. Розрахунок бере більшу з номінальної зони та дистанції гальмування за поточною моделлю. Після завершення реверсу план перебудовується від фактичного місця зупинки. Обмеження швидкості й фізичний TrackOverrun діють окремо. Короткі відрізки в межах запасу зупинки й одного відліку відхиляються. Для досяжних коротких відрізків план зменшує очікуваний пік. Для локального ходу стеля від 1 до 5 м дорівнює довжині у км/год; 6 м — 7,5 км/год, 10 м — 15 км/год, 15 м і більше — 20 км/год. Між точками — лінійна інтерполяція. Радіорежими зберігають попередню стелю. Завжди діє менше із заданої швидкості, цієї стелі та поточних захисних обмежень. Розрахований досяжний пік може бути нижчим.

У NVS зберігається профіль версії 2 з контрольною сумою. Прошивка читає й перевіряє запис перед зміною активних значень. Раніше збережену структуру версії 1 можна прочитати до першого нового збереження. Пошкоджений чи несумісний запис не застосовується. /logs2 показує фазу A–D, причину вихідної команди та максимальні затримки від завантаження. Ці максимуми не є виміром фактичного гальмівного шляху.

## Правила розробки

1. BLDC є незалежним проєктом.
2. Внутрішні залежності, тести та вебресурси знаходяться в BLDC. Єдиний виняток — спільний ігнорований secrets.local.h у корені репозиторію.
3. Під час збірки не використовуйте файли BK370.
4. Під час розробки BLDC не змінюйте BK370.
5. WebUi.h і previews/BLDC_Fold.html оновлюйте в одному коміті.
6. Перед push обов’язково успішно виконайте pio run -e main_ota.
7. Зберігайте незалежні аварійні захисти.

### Робочий хід незалежної каретки

Укажіть фактичну фізичну довжину троса, відкалібруйте центр, потім задайте окремий робочий хід центра. Наприклад, фізичні 12 м та робочі 10 м задають цілі ±5 м без додаткового обрізання. Робочий діапазон обмежений фізичною геометрією і попереднім захисним резервом поза робочою ділянкою. Налаштування робочого ходу діє до перезавантаження або зміни фізичної довжини. Профіль A–D, фізичне захисне відсічення, TrackOverrun та решта незалежних захистів збережені. DShot 0 не гарантує активного гальмування. Перевіряйте з фізичними кінцевиками та на обмеженому стенді.

### Регресійні перевірки відновлення

З каталогу BLDC запустіть `node --test tests/web_ui.test.cjs tests/last_run_page.test.cjs` та `python tests/recovery_e2e.py`. Для другого тесту потрібні Python з Playwright і встановлений Chrome. Тест підміняє WebSocket і не керує обладнанням. Нові скриншоти й JSON записуються в `.pio/audit`. Результати аудиту збережені в `tests/results`.
