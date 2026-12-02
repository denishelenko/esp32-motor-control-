#!/usr/bin/env python3
"""Update the navigational C/C++ function index inside both project READMEs."""
from pathlib import Path
import re
import subprocess
from urllib.parse import quote

MARK = '<!-- GENERATED-FUNCTION-INDEX -->'
CPP_EXT = {'.h', '.hpp', '.cpp', '.ino', '.c'}
# Preserve source line numbers; remove embedded HTML/JS and comments first.
LITERALS = re.compile(r'R"(?P<delim>[^\s()\\]{0,16})\(.*?\)(?P=delim)"|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|/\*.*?\*/|//[^\n]*', re.S)
DEF = re.compile(r'(?m)^\s*(?:(?:template\s*<[^\n]*>\s*)?)(?P<prefix>(?:[\w:<>*&\[\],]+[ \t]+)*)(?P<name>~?\w+(?:::\w+)*)\s*\((?:[^(){};]|\([^(){};]*\))*\)\s*(?:(?:const|override|final|noexcept)\s*)*(?::\s*[^;{}\n]+)?\{')
SKIP = {'if','else','for','while','switch','catch','return','do','sizeof','static_assert','decltype','applyToSelected'}
PURPOSE = {
 'begin':'Ініціалізація модуля; див. контекст класу.', 'setup':'Початкова ініціалізація прошивки.',
 'loop':'Основний цикл Arduino.', 'tick':'Періодичне обслуговування стану модуля.',
 'reset':'Скидання внутрішнього стану модуля.', 'stop':'Зупинка відповідного модуля.',
 'moveTo':'Команда руху до заданої позиції.', 'moveFor':'Команда руху із заданою тривалістю.',
 'moveDistanceM':'Переміщення на відстань у метрах.', 'moveDistanceCm':'Переміщення на відстань у сантиметрах.',
 'setSpeed':'Задання цільової швидкості/команди; одиниці залежать від сімейства.',
 'setSpeedProfile':'Валідація та встановлення параметрів профілю руху.',
 'motionZones':'Розрахунок і масштабування зон ходу.', 'speedEase':'Плавна інтерполяція smoothstep.',
 'plannedCruise':'Обмеження пікової цільової швидкості за профілем.',
 'feasibleFinish':'Досяжна кінцева швидкість з урахуванням відстані зупинки.',
 'tunedStart':'Розрахунок стартової та розгінної частини профілю.',
 'tunedEnd':'Розрахунок гальмування та кінцевої межі.',
 'wheelDuty':'PI, feed-forward, ліміт, trim та наростання PWM.',
 'updateLinear':'Балансування за лінійною швидкістю.', 'correction':'Поправка для швидшого колеса.',
 'computeTargetSpeed':'Об’єднання обмежень цільової швидкості.',
 'driveBalancedWheels':'Координація балансира та регуляторів двох коліс.',
 'serviceFinalApproach':'Обслуговування фінального наближення до цілі.',
 'beginTarget':'Підготовка руху до нової позиції.', 'canZero':'Перевірка дозволу центрування.',
 'zero':'Встановлення відносної нульової позиції.', 'resetFault':'Перевірка і скидання помилки.',
 'writeDirectionalPwm':'Керування напрямними PWM-виходами.',
 'loadDeviceName':'Читання або первинний запис hostname у NVS.',
 'validDeviceName':'Перевірка допустимого hostname.',
 'planCalibratedTrack':'Геометрія робочої ділянки за підтвердженими межами.',
 'calibratedSpeed':'Оцінка швидкості за таблицею калібрування.',
 'estimatedSpeedMps':'Оцінка швидкості в м/с за PWM та напрямком.',
 'estimatedTravelSeconds':'Розрахунковий час переміщення.',
 'updateCarriage':'Оновлення стану і оцінки переміщення вибраної GAN каретки.',
 'updateMotion':'Обслуговування руху й розрахункової позиції GAN.',
 'selectNextProgramTarget':'Вибір наступної цілі програми.',
 'sendRemoteCommand':'Передавання команди віддаленій каретці.',
 'receiveNodePacket':'Обробка пакета віддаленого вузла.',
 'receiveCommand':'Обробка отриманої команди.',
 'sendStatus':'Передавання поточного статусу.',
 'handleUiCommand':'Обробка команди вебінтерфейсу.',
 'receiveUi':'Обробка команди вебінтерфейсу BK370.',
 'reconcileUi':'Узгодження стану вебінтерфейсу.',
 'startOta':'Ініціалізація OTA.', 'startMdns':'Ініціалізація mDNS.',
 'recordPwm':'Запис зразка PWM і швидкості.', 'serializePwm':'Формування історії PWM для вебклієнта.',
 'sampleNetwork':'Запис мережевої телеметрії.', 'serveNetworkHistory':'Видача історії мережі.',
 'startTimedTest':'Початок тестового ходу з обмеженням часу.',
 'serviceMotor':'Обслуговування двигуна в калібрувальному стенді.',
 'stopLocked':'Зупинка стенда і перехід до відповідного стану.',
 'markCenter':'Позначення центра.', 'heartbeat':'Обробка повідомлення активності клієнта.',
 'motorPwmBegin':'Ініціалізація PWM.', 'servoWriteAngle':'Задання кута серво.',
 'servoDetach':'Від’єднання керування серво.', 'readRegister':'Читання регістра пристрою.',
 'writeRegister':'Запис регістра пристрою.', 'setOverCurrentLimit':'Валідація і встановлення порога струму.',
 'batteryChargePercent':'Орієнтовний відсоток заряду за напругою.',
 'speedPreset':'Перевірка коду пресета швидкості.', 'presetKmh':'Перетворення коду пресета у км/год.',
 'presetCode':'Перетворення швидкості у код пресета.',
}


def functions(source):
    clean=LITERALS.sub(lambda m: ''.join('\n' if c=='\n' else ' ' for c in m[0]), source)
    results=[]
    for match in DEF.finditer(clean):
        name=match['name']; prefix=match['prefix'].strip()
        if name in SKIP or prefix.startswith(('return','else','case','if','for','while')): continue
        # Ignore likely lambda/call statements without a return type or class-name constructor.
        if not prefix and not (name[0].isupper() or name.startswith('~')): continue
        line=clean.count('\n',0,match.start('name'))+1
        results.append((name,line))
    return results


def files(root, family):
    try:
        raw=subprocess.check_output(['git','-C',str(root),'ls-files','-z','--',family],stderr=subprocess.DEVNULL)
        candidates=[root/p for p in raw.decode('utf-8').split('\0') if p]
    except (OSError,subprocess.CalledProcessError):
        candidates=list((root/family).rglob('*'))
    return sorted(p for p in candidates if p.suffix.lower() in CPP_EXT and 'tests' not in p.relative_to(root).parts and not any(s.startswith('.') for s in p.relative_to(root).parts))


def append_index(root, family, original, overrides=None):
    root=Path(root); overrides=overrides or {}
    text=original.split(MARK,1)[0].rstrip()
    blocks=[text, MARK, '## Додаток. Покажчик функцій C/C++',
            'Автоматичний навігаційний індекс визначень: посилання ведуть на рядок у вихідному файлі. Основні алгоритми пояснені у розділах вище; допоміжні функції без перевіреного окремого опису наведено як покажчик, а не як вигадану специфікацію. Макроси, шаблони зі складним синтаксисом та JavaScript усередині HTML можуть не потрапити до цього індексу. Після редагування коду запустіть `python tools/update_function_index.py` з кореня.']
    for p in files(root,family):
        key=p.relative_to(root).as_posix()
        source=overrides.get(key)
        if source is None: source=p.read_bytes()
        names=functions(source.decode('utf-8-sig',errors='replace'))
        if not names: continue
        rel=p.relative_to(root/family).as_posix(); link=quote(rel,safe='/')
        blocks.extend(['### `'+rel+'`','| Функція | Призначення / навігація |','|---|---|'])
        for name,line in names:
            purpose=PURPOSE.get(name.rsplit('::',1)[-1], 'Допоміжна функція цього модуля; див. реалізацію за посиланням.')
            blocks.append(f'| [`{name}()`]({link}#L{line}) | {purpose} |')
    return '\n\n'.join(blocks[:4])+'\n\n'+'\n'.join(blocks[4:])+'\n'


if __name__=='__main__':
    root=Path(__file__).resolve().parents[1]
    for family in ('BK370','12GAN20-20'):
        p=root/family/'README.md'
        p.write_text(append_index(root,family,p.read_text(encoding='utf-8')),encoding='utf-8')
        print(f'Updated {family}/README.md')
