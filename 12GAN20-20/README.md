# 12GAN20-20 · керування каретками

## 1. Призначення та відмінність від BK370

Цей комплект підтримує одну автономну каретку (ESP32-S3, NodeMCU, Wemos) або дві ESP32-S3, де перша надає сайт, а друга виконує команди ESP-NOW. Для актуальної ESP32-S3 використовується TB6612FNG: обидва канали драйвера отримують спільний напрямок та PWM, кожен мотор має свій силовий міст. На відміну від BK370, позиція оцінюється за часом і калібрувальною швидкістю, а не вимірюється двома енкодерами. Не переносити логіку, GPIO або пакети BK370 в GAN без окремої перевірки.

## 2. Структура та прошивання

| Профіль PlatformIO | Роль | Завантаження |
|---|---|---|
| `single_nodemcu` | одна ESP8266 NodeMCU | USB |
| `single_d1_mini_pro` | одна Wemos | USB |
| `single_esp32s3` | одна ESP32-S3, власна AP | USB |
| `single_home_esp32s3` | одна ESP32-S3, зовнішня мережа | USB |
| `calibration_esp32s3` | стенд часу, PWM, серво та світла | USB |
| `dual_esp32s3_controller` | головна, власна AP, ESP-NOW | USB |
| `dual_esp32s3_remote` | друга каретка ESP-NOW | USB |
| `dual_home_main_serial` / `dual_home_main_ota` | головна, зовнішня мережа | USB / OTA |
| `dual_home_remote_serial` / `dual_home_remote_ota` | друга, зовнішня мережа | USB / OTA |

Відкривайте саме `12GAN20-20/PlatformIO/`. `PlatformIO/src/*.cpp` підключають відповідні Arduino-скетчі, не є окремими реалізаціями алгоритму. Усього 11 профілів; лише два home OTA вже мають підтримку OTA. Не змінюємо USB-профілі на OTA без реалізації і перевірки підтримки у firmware. ESP32-S3: espressif32 8.0.0, ESP8266: espressif8266 4.2.1, ArduinoJson 7.4.3, WebSockets 2.7.2 за поточним ini.

```powershell
pio run -e dual_home_main_serial
pio run -e dual_home_main_serial -t upload --upload-port COM7
pio run -e dual_home_remote_serial -t upload --upload-port COM8
pio run -e dual_home_main_ota -t upload --upload-port motor-control.local
pio run -e dual_home_remote_ota -t upload --upload-port motor-carriage-2.local
```

Паролі обох сімейств — у кореневому `secrets.local.h`. Для GAN: `GAN_HOME_WIFI_SSID`, `GAN_HOME_WIFI_PASSWORD`, `GAN_AP_SSID`, `GAN_AP_PASSWORD`, `GAN_CALIBRATION_SSID`, `GAN_OTA_PASSWORD`. `GAN_OTA_UPLOAD_PASSWORD` використовується тільки на ПК, якщо потрібно прошити плату зі старим паролем. Назви `motor-control` / `motor-carriage-2` встановлено в home `config.h`; вони не зберігаються в NVS як у BK370. Не запускайте одночасно різні плати з однаковим hostname: використовуйте фактичний IP, за потреби налаштуйте унікальні hostname і відповідні upload_port. Home-сценарій потребує доступу до 2,4 ГГц і узгодженого Wi-Fi каналу для ESP-NOW.

`Arduino IDE/1_Carriage_WebSite/` — три автономні варіанти; `Arduino IDE/2_Carriages_WebSite/` — головна і віддалена ESP32-S3; `Arduino IDE/Calibration_ESP32S3/` — стенд; `Home dev internet/` — домашні реалізації, у тому числі NodeMCU. Основний шлях після очищення — PlatformIO; Arduino IDE включення кореневого header необхідно окремо перевірити на конкретній версії IDE.

## 3. Підключення актуального ESP32-S3 + TB6612FNG

| ESP32-S3 | TB6612FNG / периферія |
|---|---|
| GPIO1 | AIN1 і BIN1 разом |
| GPIO2 | AIN2 і BIN2 разом |
| GPIO42 | PWMA і PWMB разом |
| GPIO21 | Серво через узгодження рівня, якщо потрібне |
| GPIO47 | PWM модуля MOSFET для світла |
| GPIO40 / GPIO41 | Червоний / зелений LED через резистори |
| 3V3 | VCC та STBY TB6612FNG, VA TXS0108E |
| 5V від Mini560 | VB TXS0108E, серво та ESP32 5V |
| GND | Спільна земля; силові повернення окремо |

AO1/AO2 — один мотор; BO1/BO2 — інший. Не з'єднувати силові виходи двох мостів. VM підбирається за номінальною напругою GAN та допустимим діапазоном драйвера; не вважати, що схема BK370 з 3S напряму автоматично підходить GAN. TXS0108E: VA=3,3 В, VB=5 В, OE до VA після перевірки модуля; A1 ← GPIO21, B1 → сигнал серво. Для MOSFET перевірити схему модуля і логічний рівень входу. Номінальний струм, пускові піки, запобіжник та тепловий режим перевіряються на реальних компонентах. Історичні NodeMCU/Wemos мають інші пін-аути: звірити `config.h` конкретного скетча (не використовувати таблицю ESP32-S3).

| Попередня плата | PWM/напрямок | Servo | LED R/G |
|---|---|---|---|
| NodeMCU v3 | GPIO5/4, PWM через IN1/IN2 | GPIO14 | GPIO16/13 |
| Wemos D1 mini Pro | GPIO5 ENA, GPIO4 IN1, GPIO12 IN2 | GPIO14 | GPIO16/13 |

## 4. Алгоритм та калібрування

В автономній реалізації `calibratedSpeed(percent,right)` оцінює швидкість за таблицею `SPEED_CALIBRATION` з окремими значеннями вправо/вліво (м/с). `setDrive()` змінює команду, `MotorOutput::tick()` підводить signed PWM до цілі, `updateMotion()` оцінює переміщення в часі та обробляє межі/цілі. Позиція накопичує похибку через навантаження, прослизання, різний опір та напругу батареї. Початкова робоча довжина автономного варіанта 16 м; програмні межі з запасом у `config.h`.

У двокаретковій реалізації `estimatedSpeedMps(index,right,speedPercent)` і `estimatedTravelSeconds()` розраховують швидкість та час для вибраної каретки й напрямку. Значення `UNCALIBRATED_SPEED_AT_100_PERCENT_MPS = 0.80f` є початковою заглушкою, не фізичним результатом. `updateCarriage()` веде стан позиції та програми; головна відправляє remote commands, віддалена приймає їх і повертає статус. Втрата свіжого зв'язку має оброблятися штатними захистами, не вимикайте їх під час тестів.

Калібрування: закріпити пристрій, визначити напрямки, виконати короткі контрольовані рухи на 1, 2, 5 с, виміряти відстань окремо для кожного напрямку та каретки, обчислити v = d/t. Починати з малої швидкості та достатнього запасу до фізичних меж. Повторити для потрібних PWM, враховувати старт/зупинку. Внести виміряні коефіцієнти у відповідний `config.h`. Не вважати оцінену позицію достовірним показником при заклинюванні, пробуксовуванні або зміні навантаження. Перед кожним циклом підтверджуйте центр; фізичні кінцеві обмежувачі незалежні від оцінки часу.

## 5. Карта файлів і функцій

| Модуль | Функції та логіка |
|---|---|
| `1_Carriage_WebSite/*/config.h` | GPIO, частота PWM, Wi-Fi, таблиця калібрування, межі, таймінги |
| `firmware_impl.h` (single) | `calibratedSpeed()` інтерполяція; `limitM()` межа; `setDrive()` команда; `updateMotion()` оцінка ходу; `chooseProgramTarget()/reachedTarget()` програма; `stopAll()` зупинка; `stateJson()/broadcastState()/handleWs()` UI; `updateHomeWifi()` STA; `setup()/loop()` життєвий цикл |
| `motor_output.h` | `begin()/stop()/setTarget()/applied()/tick()/write()` підготовка виходів, команда, плавна зміна signed PWM та запис GPIO |
| `platform_hal.h` | `motorPwmBegin()`, `servoPulse()`, `servoWriteAngle()`, `servoDetach()`, `printBootInfo()` — залежні від плати API |
| `web_ui.h` | HTML/CSS/JS та WebSocket-клієнт |
| `controller_state.h` | Стан двох кареток, режим, позиція, ціль, швидкість |
| `controller_motion.h` | `startProgram()`, `setCarriageTarget()`, `startTimedTest()`, `stopCarriage()`, `applyToSelected()`, `selectNextProgramTarget()`, `updateCarriage()`, `closeServo()` — планування, вибір каретки, завершення й облік руху |
| `controller_estimator.h` | `estimatedSpeedMps()/estimatedTravelSeconds()` оцінка за калібруванням і напрямком |
| `carriage_commands.h` | `MotorGroup::setSpeed()/moveFor()/moveDistanceM()/moveDistanceCm()/stop()` API команд |
| `controller_hardware.h` | `writeLocalMotor()/updateLocalMotor()`, `writeLocalServo()`, `writeLights()/updateLights()`, `setServoStrobe()/updateServoStrobe()` — локальні GPIO та серво/світло |
| `carriage_radio.h` | `begin()/send()/receive()/forget()/receiveCallback()` ESP-NOW, перевірка та черга повідомлень |
| `firmware_impl.h` (controller) | `nodeSeenRecently()/nodeOnline()`, `sendRemoteCommand()/receiveNodePacket()`, `handleUiCommand()/onWebSocket()/broadcastState()` мережа, команди, статус; `setup()/loop()` |
| `firmware_impl.h` (remote) | `receiveCommand()/sendStatus()` приймання команд, статус; `setup()/loop()` |
| `remote_hardware.h` | `writeMotor()/updateMotor()`, `writeServoAngle()/updateServo()`, `writeLights()/updateLights()`, `setServoStrobe()/updateServoStrobe()` |
| `event_debug.h` | Події та діагностика |
| `home_wifi_ota.h` | `HomeWifiOta`: STA, повторні підключення, mDNS, ArduinoOTA; зупинка виходів при початку OTA |
| `Calibration_ESP32S3/calibration_controller.h` | `begin()/start()/serviceMotor()/stopLocked()/requestStop()/heartbeat()/markCenter()/testLights()/sendState()` — стенд часу, захист, серво/LED, контроль оператора |
| `calibration_page.h` | Інтерфейс калібрування |
| `PlatformIO/src/*.cpp` | Точки входу та включення Arduino-скетчів |
| `PlatformIO/export-controller.ps1` | Збірка controller і створення повного flash image у `.pio/release`; не прошиває плату; bin містить локальні дані |

Послідовність single: UI → `handleWs()` → `setDrive()` → `updateMotion()` → `MotorOutput::tick()/write()`. Dual: UI → `handleUiCommand()` → `MotorGroup` / `controller_motion` → локальний `controller_hardware` або `sendRemoteCommand()` → `receiveCommand()` → `remote_hardware`. Home-варіанти зберігають загальну логіку, але додають STA та OTA для двох ESP32-S3.

## 6. Перевірка

Виконати `pio run -e single_esp32s3`, `pio run -e dual_esp32s3_controller`, `pio run -e dual_home_main_ota`, `pio run -e dual_home_remote_ota` та окремі ESP8266 builds за потреби. Перевірити напрямки та штатний STOP, реакцію на втрату Wi-Fi/ESP-NOW, серво, LED, часову похибку і калібрування. Не вважати статичний аудит підтвердженням фізичної роботи. HTML-демо: [одна каретка](web-interface-demo.html), [дві каретки](web-interface-two-carriages-demo.html).

<!-- GENERATED-FUNCTION-INDEX -->

## Додаток. Покажчик функцій C/C++

Автоматичний навігаційний індекс визначень: посилання ведуть на рядок у вихідному файлі. Основні алгоритми пояснені у розділах вище; допоміжні функції без перевіреного окремого опису наведено як покажчик, а не як вигадану специфікацію. Макроси, шаблони зі складним синтаксисом та JavaScript усередині HTML можуть не потрапити до цього індексу. Після редагування коду запустіть `python tools/update_function_index.py` з кореня.

### `Arduino IDE/1_Carriage_WebSite/ESP32S3/config.h`
| Функція | Призначення / навігація |
|---|---|
| [`safeOutputPin()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/config.h#L123) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Arduino IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h`
| Функція | Призначення / навігація |
|---|---|
| [`calibratedSpeed()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L9) | Оцінка швидкості за таблицею калібрування. |
| [`limitM()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L57) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`setServoStrobe()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L74) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateServoStrobe()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L92) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeLights()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L99) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateLight()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L106) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeServoPosition()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L139) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`stopServoCycle()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L154) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`startServoCycle()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L164) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateServoCycle()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L175) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`motorOnline()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L220) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`setDrive()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L224) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`stateJson()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L240) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`broadcastState()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L264) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`stopAll()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L272) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`chooseProgramTarget()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L280) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`reachedTarget()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L318) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateMotion()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L329) | Обслуговування руху й розрахункової позиції GAN. |
| [`handleWs()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L376) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateHomeWifi()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L484) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`setup()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L506) | Початкова ініціалізація прошивки. |
| [`loop()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/firmware_impl.h#L544) | Основний цикл Arduino. |
### `Arduino IDE/1_Carriage_WebSite/ESP32S3/motor_output.h`
| Функція | Призначення / навігація |
|---|---|
| [`begin()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/motor_output.h#L9) | Ініціалізація модуля; див. контекст класу. |
| [`stop()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/motor_output.h#L17) | Зупинка відповідного модуля. |
| [`setTarget()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/motor_output.h#L21) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`applied()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/motor_output.h#L26) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`tick()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/motor_output.h#L27) | Періодичне обслуговування стану модуля. |
| [`write()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/motor_output.h#L50) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Arduino IDE/1_Carriage_WebSite/ESP32S3/platform_hal.h`
| Функція | Призначення / навігація |
|---|---|
| [`printBootInfo()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/platform_hal.h#L12) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`motorPwmBegin()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/platform_hal.h#L18) | Ініціалізація PWM. |
| [`servoPulse()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/platform_hal.h#L22) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`servoWriteAngle()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/platform_hal.h#L30) | Задання кута серво. |
| [`servoDetach()`](Arduino%20IDE/1_Carriage_WebSite/ESP32S3/platform_hal.h#L35) | Від’єднання керування серво. |
### `Arduino IDE/1_Carriage_WebSite/NodeMCU/config.h`
| Функція | Призначення / навігація |
|---|---|
| [`safeOutputPin()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/config.h#L148) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Arduino IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h`
| Функція | Призначення / навігація |
|---|---|
| [`calibratedSpeed()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L9) | Оцінка швидкості за таблицею калібрування. |
| [`limitM()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L58) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeLights()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L71) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateLight()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L78) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeServoPosition()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L110) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`stopServoCycle()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L122) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`startServoCycle()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L132) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateServoCycle()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L143) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`motorOnline()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L188) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`setDrive()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L192) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`stateJson()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L208) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`broadcastState()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L232) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`stopAll()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L240) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`chooseProgramTarget()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L248) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`reachedTarget()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L282) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateMotion()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L291) | Обслуговування руху й розрахункової позиції GAN. |
| [`handleWs()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L338) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`setup()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L446) | Початкова ініціалізація прошивки. |
| [`loop()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/firmware_impl.h#L488) | Основний цикл Arduino. |
### `Arduino IDE/1_Carriage_WebSite/NodeMCU/motor_output.h`
| Функція | Призначення / навігація |
|---|---|
| [`begin()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/motor_output.h#L11) | Ініціалізація модуля; див. контекст класу. |
| [`stop()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/motor_output.h#L19) | Зупинка відповідного модуля. |
| [`setTarget()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/motor_output.h#L20) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`applied()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/motor_output.h#L25) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`tick()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/motor_output.h#L26) | Періодичне обслуговування стану модуля. |
| [`write()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/motor_output.h#L45) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Arduino IDE/1_Carriage_WebSite/NodeMCU/platform_hal.h`
| Функція | Призначення / навігація |
|---|---|
| [`start()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/platform_hal.h#L16) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`processNextRequest()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/platform_hal.h#L20) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`disableWifiSleep()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/platform_hal.h#L22) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateMdns()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/platform_hal.h#L23) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`printBootInfo()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/platform_hal.h#L24) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`motorPwmBegin()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/platform_hal.h#L30) | Ініціалізація PWM. |
| [`motorPwmWrite()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/platform_hal.h#L36) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`servoPulse()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/platform_hal.h#L38) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`servoWriteAngle()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/platform_hal.h#L46) | Задання кута серво. |
| [`servoDetach()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/platform_hal.h#L51) | Від’єднання керування серво. |
| [`disableWifiSleep()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/platform_hal.h#L63) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateMdns()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/platform_hal.h#L64) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`printBootInfo()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/platform_hal.h#L65) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`motorPwmBegin()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/platform_hal.h#L69) | Ініціалізація PWM. |
| [`motorPwmWrite()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/platform_hal.h#L74) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`servoWriteAngle()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/platform_hal.h#L76) | Задання кута серво. |
| [`servoDetach()`](Arduino%20IDE/1_Carriage_WebSite/NodeMCU/platform_hal.h#L84) | Від’єднання керування серво. |
### `Arduino IDE/1_Carriage_WebSite/Wemos/config.h`
| Функція | Призначення / навігація |
|---|---|
| [`safeOutputPin()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/config.h#L151) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Arduino IDE/1_Carriage_WebSite/Wemos/firmware_impl.h`
| Функція | Призначення / навігація |
|---|---|
| [`calibratedSpeed()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L9) | Оцінка швидкості за таблицею калібрування. |
| [`limitM()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L58) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeLights()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L71) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateLight()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L78) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeServoPosition()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L110) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`stopServoCycle()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L122) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`startServoCycle()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L132) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateServoCycle()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L143) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`motorOnline()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L188) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`setDrive()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L192) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`stateJson()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L208) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`broadcastState()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L232) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`stopAll()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L240) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`chooseProgramTarget()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L248) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`reachedTarget()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L282) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateMotion()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L291) | Обслуговування руху й розрахункової позиції GAN. |
| [`handleWs()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L338) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`setup()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L446) | Початкова ініціалізація прошивки. |
| [`loop()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/firmware_impl.h#L488) | Основний цикл Arduino. |
### `Arduino IDE/1_Carriage_WebSite/Wemos/motor_output.h`
| Функція | Призначення / навігація |
|---|---|
| [`begin()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/motor_output.h#L10) | Ініціалізація модуля; див. контекст класу. |
| [`stop()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/motor_output.h#L19) | Зупинка відповідного модуля. |
| [`setTarget()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/motor_output.h#L20) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`applied()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/motor_output.h#L25) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`tick()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/motor_output.h#L26) | Періодичне обслуговування стану модуля. |
| [`write()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/motor_output.h#L45) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Arduino IDE/1_Carriage_WebSite/Wemos/platform_hal.h`
| Функція | Призначення / навігація |
|---|---|
| [`start()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/platform_hal.h#L16) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`processNextRequest()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/platform_hal.h#L20) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`disableWifiSleep()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/platform_hal.h#L22) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateMdns()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/platform_hal.h#L23) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`printBootInfo()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/platform_hal.h#L24) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`motorPwmBegin()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/platform_hal.h#L30) | Ініціалізація PWM. |
| [`motorPwmWrite()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/platform_hal.h#L34) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`servoPulse()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/platform_hal.h#L36) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`servoWriteAngle()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/platform_hal.h#L44) | Задання кута серво. |
| [`servoDetach()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/platform_hal.h#L49) | Від’єднання керування серво. |
| [`disableWifiSleep()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/platform_hal.h#L61) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateMdns()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/platform_hal.h#L62) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`printBootInfo()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/platform_hal.h#L63) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`motorPwmBegin()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/platform_hal.h#L67) | Ініціалізація PWM. |
| [`motorPwmWrite()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/platform_hal.h#L70) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`servoWriteAngle()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/platform_hal.h#L72) | Задання кута серво. |
| [`servoDetach()`](Arduino%20IDE/1_Carriage_WebSite/Wemos/platform_hal.h#L80) | Від’єднання керування серво. |
### `Arduino IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/carriage_radio.h`
| Функція | Призначення / навігація |
|---|---|
| [`begin()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/carriage_radio.h#L38) | Ініціалізація модуля; див. контекст класу. |
| [`receive()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/carriage_radio.h#L57) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`send()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/carriage_radio.h#L61) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`forget()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/carriage_radio.h#L74) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`receiveCallback()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/carriage_radio.h#L84) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Arduino IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/event_debug.h`
| Функція | Призначення / навігація |
|---|---|
| [`eventLog()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/event_debug.h#L10) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`diagnosticMotor()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/event_debug.h#L29) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`diagnosticServo()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/event_debug.h#L50) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`diagnosticLed()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/event_debug.h#L59) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Arduino IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/firmware_impl.h`
| Функція | Призначення / навігація |
|---|---|
| [`sendStatus()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/firmware_impl.h#L23) | Передавання поточного статусу. |
| [`receiveCommand()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/firmware_impl.h#L33) | Обробка отриманої команди. |
| [`setup()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/firmware_impl.h#L63) | Початкова ініціалізація прошивки. |
| [`loop()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/firmware_impl.h#L96) | Основний цикл Arduino. |
### `Arduino IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/remote_hardware.h`
| Функція | Призначення / навігація |
|---|---|
| [`setServoStrobe()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/remote_hardware.h#L10) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateServoStrobe()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/remote_hardware.h#L28) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeServoAngle()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/remote_hardware.h#L35) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeLights()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/remote_hardware.h#L45) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateLights()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/remote_hardware.h#L52) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeMotor()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/remote_hardware.h#L74) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateMotor()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/remote_hardware.h#L88) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateServo()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Carriage_2/remote_hardware.h#L111) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Arduino IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_commands.h`
| Функція | Призначення / навігація |
|---|---|
| [`MotorGroup()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_commands.h#L7) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`setSpeed()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_commands.h#L8) | Задання цільової швидкості/команди; одиниці залежать від сімейства. |
| [`moveFor()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_commands.h#L17) | Команда руху із заданою тривалістю. |
| [`moveDistanceM()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_commands.h#L22) | Переміщення на відстань у метрах. |
| [`moveDistanceCm()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_commands.h#L29) | Переміщення на відстань у сантиметрах. |
| [`stop()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_commands.h#L30) | Зупинка відповідного модуля. |
### `Arduino IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_radio.h`
| Функція | Призначення / навігація |
|---|---|
| [`begin()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_radio.h#L38) | Ініціалізація модуля; див. контекст класу. |
| [`receive()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_radio.h#L57) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`send()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_radio.h#L61) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`forget()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_radio.h#L74) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`receiveCallback()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_radio.h#L84) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Arduino IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_estimator.h`
| Функція | Призначення / навігація |
|---|---|
| [`estimatedSpeedMps()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_estimator.h#L4) | Оцінка швидкості в м/с за PWM та напрямком. |
| [`estimatedTravelSeconds()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_estimator.h#L15) | Розрахунковий час переміщення. |
### `Arduino IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_hardware.h`
| Функція | Призначення / навігація |
|---|---|
| [`setServoStrobe()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_hardware.h#L10) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateServoStrobe()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_hardware.h#L28) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeLocalMotor()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_hardware.h#L35) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeLights()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_hardware.h#L49) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateLights()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_hardware.h#L56) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateLocalMotor()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_hardware.h#L78) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeLocalServo()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_hardware.h#L102) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Arduino IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_motion.h`
| Функція | Призначення / навігація |
|---|---|
| [`closeServo()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_motion.h#L15) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`startProgram()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_motion.h#L23) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`setCarriageTarget()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_motion.h#L38) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`stopCarriage()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_motion.h#L47) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`startTimedTest()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_motion.h#L58) | Початок тестового ходу з обмеженням часу. |
| [`selectNextProgramTarget()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_motion.h#L75) | Вибір наступної цілі програми. |
| [`updateCarriage()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_motion.h#L117) | Оновлення стану і оцінки переміщення вибраної GAN каретки. |
### `Arduino IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/event_debug.h`
| Функція | Призначення / навігація |
|---|---|
| [`eventLog()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/event_debug.h#L10) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`diagnosticMotor()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/event_debug.h#L29) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`diagnosticServo()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/event_debug.h#L50) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`diagnosticLed()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/event_debug.h#L59) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Arduino IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h`
| Функція | Призначення / навігація |
|---|---|
| [`nodeSeenRecently()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L37) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`nodeOnline()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L38) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`sendRemoteCommand()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L44) | Передавання команди віддаленій каретці. |
| [`receiveNodePacket()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L57) | Обробка пакета віддаленого вузла. |
| [`broadcastState()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L95) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`handleUiCommand()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L132) | Обробка команди вебінтерфейсу. |
| [`onWebSocket()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L213) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`setup()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L217) | Початкова ініціалізація прошивки. |
| [`loop()`](Arduino%20IDE/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L260) | Основний цикл Arduino. |
### `Arduino IDE/Calibration_ESP32S3/calibration_controller.h`
| Функція | Призначення / навігація |
|---|---|
| [`active()`](Arduino%20IDE/Calibration_ESP32S3/calibration_controller.h#L49) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateLightsLocked()`](Arduino%20IDE/Calibration_ESP32S3/calibration_controller.h#L60) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`stopLocked()`](Arduino%20IDE/Calibration_ESP32S3/calibration_controller.h#L83) | Зупинка стенда і перехід до відповідного стану. |
| [`serviceMotor()`](Arduino%20IDE/Calibration_ESP32S3/calibration_controller.h#L100) | Обслуговування двигуна в калібрувальному стенді. |
| [`number()`](Arduino%20IDE/Calibration_ESP32S3/calibration_controller.h#L135) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`reject()`](Arduino%20IDE/Calibration_ESP32S3/calibration_controller.h#L148) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`sendState()`](Arduino%20IDE/Calibration_ESP32S3/calibration_controller.h#L152) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`start()`](Arduino%20IDE/Calibration_ESP32S3/calibration_controller.h#L178) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`heartbeat()`](Arduino%20IDE/Calibration_ESP32S3/calibration_controller.h#L207) | Обробка повідомлення активності клієнта. |
| [`requestStop()`](Arduino%20IDE/Calibration_ESP32S3/calibration_controller.h#L217) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`testLights()`](Arduino%20IDE/Calibration_ESP32S3/calibration_controller.h#L227) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`markCenter()`](Arduino%20IDE/Calibration_ESP32S3/calibration_controller.h#L250) | Позначення центра. |
| [`begin()`](Arduino%20IDE/Calibration_ESP32S3/calibration_controller.h#L259) | Ініціалізація модуля; див. контекст класу. |
### `Arduino IDE/Calibration_ESP32S3/Calibration_ESP32S3.ino`
| Функція | Призначення / навігація |
|---|---|
| [`setup()`](Arduino%20IDE/Calibration_ESP32S3/Calibration_ESP32S3.ino#L3) | Початкова ініціалізація прошивки. |
| [`loop()`](Arduino%20IDE/Calibration_ESP32S3/Calibration_ESP32S3.ino#L4) | Основний цикл Arduino. |
### `Home dev internet/2_Carriages_WebSite/ESP32S3_Carriage_2/carriage_radio.h`
| Функція | Призначення / навігація |
|---|---|
| [`begin()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/carriage_radio.h#L38) | Ініціалізація модуля; див. контекст класу. |
| [`receive()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/carriage_radio.h#L57) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`send()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/carriage_radio.h#L61) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`forget()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/carriage_radio.h#L74) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`receiveCallback()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/carriage_radio.h#L84) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Home dev internet/2_Carriages_WebSite/ESP32S3_Carriage_2/event_debug.h`
| Функція | Призначення / навігація |
|---|---|
| [`eventLog()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/event_debug.h#L10) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`diagnosticMotor()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/event_debug.h#L29) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`diagnosticServo()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/event_debug.h#L50) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`diagnosticLed()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/event_debug.h#L59) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Home dev internet/2_Carriages_WebSite/ESP32S3_Carriage_2/firmware_impl.h`
| Функція | Призначення / навігація |
|---|---|
| [`sendStatus()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/firmware_impl.h#L25) | Передавання поточного статусу. |
| [`receiveCommand()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/firmware_impl.h#L35) | Обробка отриманої команди. |
| [`prepareForOta()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/firmware_impl.h#L66) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`setup()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/firmware_impl.h#L77) | Початкова ініціалізація прошивки. |
| [`loop()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/firmware_impl.h#L109) | Основний цикл Arduino. |
### `Home dev internet/2_Carriages_WebSite/ESP32S3_Carriage_2/home_wifi_ota.h`
| Функція | Призначення / навігація |
|---|---|
| [`begin()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/home_wifi_ota.h#L12) | Ініціалізація модуля; див. контекст класу. |
| [`service()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/home_wifi_ota.h#L31) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`connecting()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/home_wifi_ota.h#L48) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updating()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/home_wifi_ota.h#L49) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`attemptConnect()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/home_wifi_ota.h#L52) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`abandonAttempt()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/home_wifi_ota.h#L59) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`checkConnection()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/home_wifi_ota.h#L66) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`startServices()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/home_wifi_ota.h#L75) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Home dev internet/2_Carriages_WebSite/ESP32S3_Carriage_2/remote_hardware.h`
| Функція | Призначення / навігація |
|---|---|
| [`setServoStrobe()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/remote_hardware.h#L10) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateServoStrobe()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/remote_hardware.h#L28) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeServoAngle()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/remote_hardware.h#L35) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeLights()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/remote_hardware.h#L45) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateLights()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/remote_hardware.h#L52) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeMotor()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/remote_hardware.h#L74) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateMotor()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/remote_hardware.h#L88) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateServo()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Carriage_2/remote_hardware.h#L111) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Home dev internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_commands.h`
| Функція | Призначення / навігація |
|---|---|
| [`MotorGroup()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_commands.h#L7) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`setSpeed()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_commands.h#L8) | Задання цільової швидкості/команди; одиниці залежать від сімейства. |
| [`moveFor()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_commands.h#L17) | Команда руху із заданою тривалістю. |
| [`moveDistanceM()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_commands.h#L22) | Переміщення на відстань у метрах. |
| [`moveDistanceCm()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_commands.h#L29) | Переміщення на відстань у сантиметрах. |
| [`stop()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_commands.h#L30) | Зупинка відповідного модуля. |
### `Home dev internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_radio.h`
| Функція | Призначення / навігація |
|---|---|
| [`begin()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_radio.h#L38) | Ініціалізація модуля; див. контекст класу. |
| [`receive()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_radio.h#L57) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`send()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_radio.h#L61) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`forget()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_radio.h#L74) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`receiveCallback()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/carriage_radio.h#L84) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Home dev internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_estimator.h`
| Функція | Призначення / навігація |
|---|---|
| [`estimatedSpeedMps()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_estimator.h#L4) | Оцінка швидкості в м/с за PWM та напрямком. |
| [`estimatedTravelSeconds()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_estimator.h#L15) | Розрахунковий час переміщення. |
### `Home dev internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_hardware.h`
| Функція | Призначення / навігація |
|---|---|
| [`setServoStrobe()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_hardware.h#L10) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateServoStrobe()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_hardware.h#L28) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeLocalMotor()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_hardware.h#L35) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeLights()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_hardware.h#L49) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateLights()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_hardware.h#L56) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateLocalMotor()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_hardware.h#L78) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeLocalServo()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_hardware.h#L102) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Home dev internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_motion.h`
| Функція | Призначення / навігація |
|---|---|
| [`closeServo()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_motion.h#L15) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`startProgram()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_motion.h#L23) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`setCarriageTarget()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_motion.h#L38) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`stopCarriage()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_motion.h#L47) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`startTimedTest()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_motion.h#L58) | Початок тестового ходу з обмеженням часу. |
| [`selectNextProgramTarget()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_motion.h#L75) | Вибір наступної цілі програми. |
| [`updateCarriage()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/controller_motion.h#L117) | Оновлення стану і оцінки переміщення вибраної GAN каретки. |
### `Home dev internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/event_debug.h`
| Функція | Призначення / навігація |
|---|---|
| [`eventLog()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/event_debug.h#L10) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`diagnosticMotor()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/event_debug.h#L29) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`diagnosticServo()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/event_debug.h#L50) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`diagnosticLed()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/event_debug.h#L59) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Home dev internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h`
| Функція | Призначення / навігація |
|---|---|
| [`nodeSeenRecently()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L39) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`nodeOnline()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L40) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`sendRemoteCommand()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L46) | Передавання команди віддаленій каретці. |
| [`receiveNodePacket()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L59) | Обробка пакета віддаленого вузла. |
| [`broadcastState()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L97) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`handleUiCommand()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L134) | Обробка команди вебінтерфейсу. |
| [`onWebSocket()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L215) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`prepareForOta()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L219) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`setup()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L231) | Початкова ініціалізація прошивки. |
| [`loop()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/firmware_impl.h#L268) | Основний цикл Arduino. |
### `Home dev internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/home_wifi_ota.h`
| Функція | Призначення / навігація |
|---|---|
| [`begin()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/home_wifi_ota.h#L12) | Ініціалізація модуля; див. контекст класу. |
| [`service()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/home_wifi_ota.h#L31) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`connecting()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/home_wifi_ota.h#L48) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updating()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/home_wifi_ota.h#L49) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`attemptConnect()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/home_wifi_ota.h#L52) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`abandonAttempt()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/home_wifi_ota.h#L59) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`checkConnection()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/home_wifi_ota.h#L66) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`startServices()`](Home%20dev%20internet/2_Carriages_WebSite/ESP32S3_Controller_Carriage_1/home_wifi_ota.h#L75) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Home dev internet/NodeMCU/config.h`
| Функція | Призначення / навігація |
|---|---|
| [`safeOutputPin()`](Home%20dev%20internet/NodeMCU/config.h#L158) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Home dev internet/NodeMCU/firmware_impl.h`
| Функція | Призначення / навігація |
|---|---|
| [`calibratedSpeed()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L9) | Оцінка швидкості за таблицею калібрування. |
| [`limitM()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L58) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeLights()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L71) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateLight()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L78) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`writeServoPosition()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L110) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`stopServoCycle()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L122) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`startServoCycle()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L132) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateServoCycle()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L143) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`motorOnline()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L188) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`setDrive()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L192) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`stateJson()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L208) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`broadcastState()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L232) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`stopAll()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L240) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`chooseProgramTarget()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L248) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`reachedTarget()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L282) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateMotion()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L291) | Обслуговування руху й розрахункової позиції GAN. |
| [`handleWs()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L338) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`setup()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L446) | Початкова ініціалізація прошивки. |
| [`loop()`](Home%20dev%20internet/NodeMCU/firmware_impl.h#L511) | Основний цикл Arduino. |
### `Home dev internet/NodeMCU/motor_output.h`
| Функція | Призначення / навігація |
|---|---|
| [`begin()`](Home%20dev%20internet/NodeMCU/motor_output.h#L11) | Ініціалізація модуля; див. контекст класу. |
| [`stop()`](Home%20dev%20internet/NodeMCU/motor_output.h#L19) | Зупинка відповідного модуля. |
| [`setTarget()`](Home%20dev%20internet/NodeMCU/motor_output.h#L20) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`applied()`](Home%20dev%20internet/NodeMCU/motor_output.h#L25) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`tick()`](Home%20dev%20internet/NodeMCU/motor_output.h#L26) | Періодичне обслуговування стану модуля. |
| [`write()`](Home%20dev%20internet/NodeMCU/motor_output.h#L45) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
### `Home dev internet/NodeMCU/platform_hal.h`
| Функція | Призначення / навігація |
|---|---|
| [`start()`](Home%20dev%20internet/NodeMCU/platform_hal.h#L16) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`processNextRequest()`](Home%20dev%20internet/NodeMCU/platform_hal.h#L20) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`disableWifiSleep()`](Home%20dev%20internet/NodeMCU/platform_hal.h#L22) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateMdns()`](Home%20dev%20internet/NodeMCU/platform_hal.h#L23) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`printBootInfo()`](Home%20dev%20internet/NodeMCU/platform_hal.h#L24) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`motorPwmBegin()`](Home%20dev%20internet/NodeMCU/platform_hal.h#L30) | Ініціалізація PWM. |
| [`motorPwmWrite()`](Home%20dev%20internet/NodeMCU/platform_hal.h#L36) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`servoPulse()`](Home%20dev%20internet/NodeMCU/platform_hal.h#L38) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`servoWriteAngle()`](Home%20dev%20internet/NodeMCU/platform_hal.h#L46) | Задання кута серво. |
| [`servoDetach()`](Home%20dev%20internet/NodeMCU/platform_hal.h#L51) | Від’єднання керування серво. |
| [`disableWifiSleep()`](Home%20dev%20internet/NodeMCU/platform_hal.h#L63) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`updateMdns()`](Home%20dev%20internet/NodeMCU/platform_hal.h#L64) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`printBootInfo()`](Home%20dev%20internet/NodeMCU/platform_hal.h#L65) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`motorPwmBegin()`](Home%20dev%20internet/NodeMCU/platform_hal.h#L69) | Ініціалізація PWM. |
| [`motorPwmWrite()`](Home%20dev%20internet/NodeMCU/platform_hal.h#L74) | Допоміжна функція цього модуля; див. реалізацію за посиланням. |
| [`servoWriteAngle()`](Home%20dev%20internet/NodeMCU/platform_hal.h#L76) | Задання кута серво. |
| [`servoDetach()`](Home%20dev%20internet/NodeMCU/platform_hal.h#L84) | Від’єднання керування серво. |
