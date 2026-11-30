# Технические находки

## Как устроен монитор на Samsung dhd

Драйвер `dhd` (101.16.90) содержит штатную поддержку монитора (`WL_MONITOR`):

- `dhd_ioctl_entry` перехватывает ioctl `WLC_SET_MONITOR` (108);
- вызывает `dhd_set_monitor` → `dhd_add_monitor_if`;
- создаётся netdev **radiotap0** с типом `ARPHRD_IEEE80211_RADIOTAP`;
- RX-путь при `monitor_type != 0` маршрутизирует пакеты с флагом
  `BCMPCIE_PKT_FLAGS_FRAME_802_11` в `dhd_rx_mon_pkt` → radiotap0.

Нужна мониторная прошивка: `/vendor/firmware/bcmdhd_mon.bin_b1` (18.41.117 B1 Monitor).
Подключается через `firmware_path=bcmdhd_mon.bin` (суффикс `_b1` драйвер добавляет сам).

## Порядок включения (важно)

1. `ip link set wlan0 up`
2. `WLC_SET_CHANNEL` (30) — канал, **до** монитора (иначе `EINVAL`);
3. `WLC_SET_MONITOR` (108) = 1;
4. `ip link set radiotap0 up`;
5. читать AF_PACKET с `radiotap0` и писать pcap (linktype 127).

## Почему не патчить ядро

В `dhd_prot_process_msgbuf_infocpl` (dhd_msgbuf.c) стоит проверка:

```c
if (dhd_monitor_enabled(dhd, ifidx)) {
    if (msg->flags & BCMPCIE_PKT_FLAGS_FRAME_802_11) { dhd_rx_mon_pkt(...); continue; }
    else DHD_ERROR(("Received non 802.11 packet, when monitor mode is enabled\n"));
}
```

NOP этой проверки (наш бинарный патч по файловому смещению `0xb92d10` в Image)
заставляет в мониторный путь идти **все** пакеты, включая Ethernet, которые
`dhd_rx_mon_pkt` разбирает как радиотап. В дампе появляются тысячи
«association request» из мусора, а настоящие данные и EAPOL исчезают.
С мониторной прошивкой Samsung патч не нужен — она сама ставит флаг 802.11.
Итог: патч откатили.

## nexmon на этой платформе

Патч прошивки nexmon (сборка V0lk3n для 18.41.113) грузится и принимает команды:

- ioctl `0x600` возвращает строку `18_41_8_113_sta (nexmon.org: 986e-1)`;
- ioctl `0x613` (nexmon monitor) и `408` (NEX_INJECT_FRAME) возвращают 0;
- инъекция работает: направленный деаут выбивает клиента (в журнале `reason=7`).

Но монитор nexmon на этой сборке отдаёт только управляющие кадры (ACK/RTS):
ни биконов, ни данных, ни EAPOL. Поэтому рукопожатие ловим самсунговской прошивкой.

## LD_PRELOAD-шим

nexmon-модуль кладёт `libnexmon.so` в `/system/lib` (32-битный путь), а 64-битные
`airodump-ng`/`aireplay-ng` его не находят (`CANNOT LINK EXECUTABLE`).
Фикс — модуль `nxfix` с копией в `/system/lib64`.
Запуск: `LD_PRELOAD=/system/lib64/libnexmon.so airodump-ng wlan0`.

`aireplay-ng --test` на этом FW даёт 0% и конфликтует с `airodump` за шим;
деауты надёжнее слать своим ioctl `408`.

## Что проверено на устройстве

- Samsung FW: 28 518 кадров за 240 с, радиотап, канал 2462 МГц, биконы и данные;
- поймано 4 EAPOL-кадра (message 3 AP + ответы клиента) при переподключении Redmi;
- `aircrack-ng` успешно подобрал словарный пароль тестовой сети (подробности стенда не публикуются).
