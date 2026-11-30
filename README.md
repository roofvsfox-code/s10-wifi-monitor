# Samsung Galaxy S10+ (beyond2lte, BCM4375b1) — мониторинг Wi-Fi на встроенной карте

[English version](README.en.md)

Internal-Wi-Fi monitor mode on the Samsung Galaxy S10+ **without an external USB adapter**,
plus WPA2 handshake capture and offline cracking — on LineageOS 23.2 + Magisk + Kali NetHunter.

![status](https://img.shields.io/badge/monitor-works-brightgreen)
![status](https://img.shields.io/badge/handshake%20capture-works-brightgreen)
![status](https://img.shields.io/badge/injection-nexmon%20FW%20only-yellow)

## Что работает (проверено на живом устройстве)

| Возможность | Статус | Как |
|---|---|---|
| Монитор на встроенной карте (радиотап, биконы, данные) | ✅ | мониторная прошивка Samsung `bcmdhd_mon.bin_b1` + драйвер `dhd` |
| Захват WPA2-рукопожатия | ✅ | `radiotap0` → pcap → 4 EAPOL-кадра |
| Словарный подбор (`aircrack-ng`) | ✅ | проверен на собственном тестовом стенде (детали не публикуются) |
| Инъекция кадров (деаут) | ⚠️ | только на nexmon-прошивке, ioctl `408` |
| Монитор и инъекция одновременно | ❌ | прошивки разные; см. «Ограничения» |

## Железо и софт

- Samsung **Galaxy S10+** SM-G975F (beyond2lte, Exynos 9820), чип Wi-Fi **BCM4375b1**
  (имя репозитория `s10-wifi-monitor` — сокращение; целевое устройство именно **S10+**, не S10/S10e)
- LineageOS 23.2 (Android 16), Magisk 30.7, NetHunter kernel 4.14.356-v0lk3n
- Samsung monitor firmware **18.41.117 (B1 Monitor)** из `/vendor/firmware/bcmdhd_mon.bin_b1`
- Original (unpatched) kernel required — see docs/FINDINGS.md

## Установка

1. Magisk-модуль `magisk/dhdmon` — загружает мониторную прошивку Samsung при старте
   (пишет `bcmdhd_mon.bin` в `/sys/module/dhd/parameters/firmware_path`).
2. Magisk-модуль `magisk/wlcmon` — кладёт утилиту `wlcmon2` в `/system/bin`.
3. Для nexmon-пути: установите nexmon-модуль (например, `nexmon-s10.zip`) и `magisk/nxfix`
   — он добавляет `libnexmon.so` в `/system/lib64` (без этого 64-битные `airodump-ng`/`aireplay-ng`
   не стартуют).
4. Перезагрузка.

## Использование

### Монитор и рукопожатие (Samsung FW)

```sh
# на телефоне, из root-контекста (Magisk service.sh или su с CAP_NET_ADMIN)
wlcmon2 sdump 120 /data/local/tmp/mon.pcap 11
```

Во время захвата клиент сети должен переподключиться. Годится любое устройство,
которым вы управляете — второй телефон, ноутбук, сам роутер. Кабель не нужен.
Пример с ноутбука (NetworkManager):

```sh
nmcli connection down FoxVs; sleep 3; nmcli connection up FoxVs
```

С телефона-клиента: `adb shell svc wifi disable; sleep 5; adb shell svc wifi enable`.

Подбор можно делать прямо на телефоне (через демон, см. ниже) — `aircrack-ng` и словарь
`/data/local/tmp/rockyou.txt` уже там.

Подбор:

```sh
aircrack-ng -w rockyou.txt -b <BSSID> mon.pcap
```

### Переподключение устройств сети (кнопки 5–7)

- «5. Найти устройства в сети» — слушает эфир и собирает MAC подключённых клиентов
  выбранной сети (по data-кадрам);
- «6. Переподключить всех» — деаут broadcast + по каждому найденному клиенту;
- «7. Переподключить это» — деаут только выбранному устройству.

Команды скрипта: `clients <bssid> <канал> <сек>`, `kickall <bssid> <mac1,mac2,...> <n>`,
`kick <bssid> <mac> <n>`. Все они сами переключают прошивку на nexmon и возвращают мониторную.

### Держать клиентов отключёнными (кнопки 8–10)

- «8. Держать всех» / «9. Держать это» — цикл деаутов (broadcast + адресно) с паузой ~1 с,
  пока не нажмёшь «10. Стоп» (приложение кладёт файл `stop` в свою папку, цикл его видит) или
  не истечёт 10 минут.
- Проверено: за 15–25 с уходит 16–22 деаута, клиент постоянно отваливается (`Reason: 7`).
- Ограничение: клиент успевает переподключиться между деаутами, поэтому это «флаппинг»,
  а не гарантированная блокировка. Полный блок требует другой тактики (например, PMF-обхода нет).

### Деауты (кнопка 3)

Скрипт сам переключает прошивку на nexmon, шлёт деауты и возвращает мониторную —
без перезагрузки (переключение ~15-20 с, Wi-Fi на это время отключается):

```sh
# broadcast-деаут всей сети
s10ctl.sh deauth 88:9E:96:8A:C7:0E 20
# точечный деаут конкретного клиента
s10ctl.sh deauth 88:9E:96:8A:C7:0E 00:25:D3:D0:11:65 20
```

Проверено: после деаутов клиент отваливается (`deauthenticated ... Reason: 7`),
прошивка автоматически возвращается на мониторную Samsung.

### Инъекция (nexmon FW)

```sh
wlcmon2 inject c00000000025d3d01165889e968ac70e889e968ac70e00000700
```

Формат буфера ioctl `408`: `[u16 len][pad][type=0] + 802.11-кадр`.
`type=0` — прошивка сама добавит фиктивный radiotap-заголовок.

### Захват монитором через nexmon + шим

```sh
wlcmon2 monup 0x100B
LD_PRELOAD=/system/lib64/libnexmon.so airodump-ng wlan0
```

## Приложение с кнопками (S10 Wi-Fi)

В `app/` — простое Android-приложение (APK `app/s10ctl.apk`): кнопки
«Сканировать сети» → выбор сети из списка → «Поймать рукопожатие», «Деауты», «Подобрать пароль».
Root приложению не нужен: оно пишет команду в свою папку, а рут-демон из Magisk-модуля `magisk/s10d`
(`scripts/s10d.sh`) выполняет её и возвращает результат.

Есть и CLI-канал для отладки без экрана:

```sh
adb shell 'echo scan > /data/local/tmp/s10cmd; sleep 50; cat /data/local/tmp/s10out'
```

Команды скрипта `scripts/s10ctl.sh`: `scan`, `capture <bssid> <канал> <сек> <файл>`,
`auto <bssid> <канал> <сек> <файл>` (захват + подбор сразу), `deauth <bssid> [клиент] [n]`,
`crack <файл> <bssid>`, `fw`, `sys`.

Кнопка «Поймать и подобрать» в приложении запускает именно `auto`: монитор → pcap →
`aircrack-ng` с rockyou, всё на телефоне.

Важно: перед монитором Wi-Fi надо выключить и поднять интерфейс вручную
(`cmd wifi set-wifi-enabled disabled; ip link set wlan0 up`) — тогда драйвер
загружает прошивку и не ассоциируется, и монитор получает настоящие радиотап-кадры.

## Ограничения (честно)

- **Монитор и инъекция не работают одновременно** на встроенной карте:
  полноценный приём даёт только самсунговская мониторная прошивка,
  а инъекцию умеет только nexmon-прошивка. Это разные образы.
- nexmon-монитор на этой сборке отдаёт лишь ACK/RTS (ни биконов, ни данных) —
  поэтому рукопожатие ловится самсунговской прошивкой.
- NOP-патч драйвера (игнорировать флаг `FRAME_802_11`) **вреден**: Ethernet-кадры
  попадают в мониторный путь и превращаются в мусор. Не использовать.
- Внешний USB-адаптер (AR9271/RTL8812AU) решает всё сразу, но цель проекта — без него.

Подробности и ход исследования — в [docs/FINDINGS.md](docs/FINDINGS.md), планы — в [docs/ROADMAP.md](docs/ROADMAP.md).

## Правовая оговорка

Только для собственных сетей и с согласия владельца. Несанкционированный аудит чужих сетей незаконен.

## Лицензия

GPL-3.0 (код утилиты); nexmon — GPL-3.0, (c) SEEMOO Lab.
