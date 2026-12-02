# Карта файлів та функцій BK370

> Актуальні зміни параметрів, профілю та статистики запуску: [MOTION_TRAVEL_UK.md](MOTION_TRAVEL_UK.md). Цей документ має пріоритет над старими значеннями.


Актуальна структура після рефакторингу. Файли в `src/` спільні для профілів, а не копії по кожному середовищу. Змінюючи алгоритм в одному модулі, отримуємо його в усіх робочих профілях при збірці.

```text
BK370/
├── platformio.ini          # 20 профілів AP / STA OTA
├── PlatformIO/main.cpp     # Вибір ролі та точки входу
├── Arduino IDE/            # Альтернативні Arduino entrypoints
├── src/
│   ├── Motion.h            # Фасад підсистеми руху
│   ├── MotionTypes.h       # Direction, Mode, Op, Command, Status
│   ├── MotionTuning.h      # Налаштування та валідація профілю
│   ├── MotorGroup.h        # Координація двох моторів, рух, зупинка, межі
│   ├── CarriageControl.h   # Команди каретки, серво, живлення
│   ├── SpeedProfile.h      # Математика зон, S-крива, гальмування
│   ├── SpeedController.h   # PI окремого колеса, PWM, стартова допомога
│   ├── WheelBalance.h      # Корекція швидшого колеса
│   ├── MotorFeedback.h     # Контроль відліків енкодера і напрямку
│   ├── MotorOutput.h       # PWM по правильному каналу напрямку
│   ├── Hardware.h          # Апаратні інтерфейси, енкодери, серво
│   ├── EncoderCalibration.h# Допоміжна логіка калібрування енкодерів
│   ├── BatteryMonitor.h    # INA226, живлення, захисти
│   ├── Settings.h          # GPIO, механічні параметри, межі, стандартні значення
│   ├── BK370Carriage.h     # Wi-Fi, OTA, ESP-NOW, WebSocket, JSON
│   ├── SharedUiState.h     # Спільні чернетки, стан UI, право керування
│   ├── WebUi.h             # Основний сайт
│   ├── MotorCalibration.h  # Окремий PWM-стенд для калібрування двигунів
│   ├── PwmHistory.h        # Кільцевий буфер PWM і швидкостей
│   ├── EventLog.h          # Serial і збережені події
│   ├── LogPage.h           # Графіки та журнал у браузері
│   ├── MainOtaSettings.h   # SSID, пароль Wi-Fi та OTA
│   └── TrackCalibrationPlan.h # Неактивна геометрія майбутнього калібрування
├── tests/                 # Host-тести C++ та JS
├── MOTION_TUNING_UK.md     # Параметри, алгоритм, обмеження
└── TUNING_TEST_RESULTS.txt # Результати поточного тестування
```

## Шлях команди руху

`WebUi.h` → WebSocket → `Firmware::receiveUi()` (`BK370Carriage.h`) → локально `Carriage::execute()` (`CarriageControl.h`) або ESP-NOW до другої каретки → `MotorGroup::moveTo()` / `jog()` / `startProgram()` → `beginTarget()` → `start()` → `tick()`.

Назву обробника конкретної команди можна знайти за `Op::Target`, `Op::Jog`, `Op::SpeedProfile`, `Op::Zero`, `Op::Stop`.

## Що відкривати для конкретної зміни

| Потрібна зміна | Файл | Функція / клас |
|---|---|---|
| Стандартні поля нового профілю | MotionTuning.h, Settings.h | MotionTuning, DefaultStartSpeedDkmh, DefaultFinishSpeedDkmh, DefaultDecelDm |
| Початок / заміна руху | MotorGroup.h | start(), beginTarget(), moveTo(), jog() |
| Плавний розгін | SpeedProfile.h | tunedStart(), speedEase() |
| Зони короткого сегмента | SpeedProfile.h | motionZones() |
| Зниження швидкості наприкінці | SpeedProfile.h | tunedEnd() |
| Об'єднання обмежень швидкості | MotorGroup.h | computeTargetSpeed() |
| Кінцеве вимкнення PWM | MotorGroup.h | serviceFinalApproach(), stopLeadM(), stop() |
| PWM і реакція на опір | SpeedController.h | wheelDuty() |
| Баланс M1/M2 | WheelBalance.h | updateLinear(), correction(), reset() |
| Виклик регуляторів | MotorGroup.h | driveBalancedWheels() |
| Захист від розбіжності та відсутності відліків | MotorGroup.h, MotorFeedback.h | tick(), latch(), MotorFeedbackCheck::sample() |
| Вихід PWM у потрібному напрямку | MotorGroup.h, MotorOutput.h | write(), writeDirectionalPwm() |
| Нульова точка та скидання помилок | MotorGroup.h | zero(), canZero(), resetFault() |
| Користувацькі параметри | WebUi.h, SharedUiState.h | rampFields, rampSettings, SharedUiState::valid() |
| Приймання й підтвердження параметрів | BK370Carriage.h, CarriageControl.h, MotorGroup.h | receiveUi(), reconcileUi(), setSpeedProfile() |
| 7.5 км/год і пресети | Settings.h, WebUi.h | presetCode(), presetKmh(), speedPreset() |
| Графік PWM/швидкості | PwmHistory.h, BK370Carriage.h, LogPage.h | record(), recordPwm(), serializePwm(), drawPlot() |
| Майбутня геометрія меж | TrackCalibrationPlan.h | planCalibratedTrack() — не викликається |

`MotorGroup::tick()` координує захисти й опитування енкодерів; після них викликає `computeTargetSpeed()` → `driveBalancedWheels()` → `reportDrive()`. `driveBalancedWheels()` викликає балансир, `wheelDuty()` для кожного колеса й `write()` для фізичних каналів. На підйомі окрема примусова надбавка PWM не потрібна: PI реагує на дефіцит швидкості, а загальна стеля не зменшується від наближення до краю. Відсутність тяги або зчеплення не обходить захист.

Старі документи збережені для історії; актуальні параметри та структура в цьому файлі й `MOTION_TUNING_UK.md`.
