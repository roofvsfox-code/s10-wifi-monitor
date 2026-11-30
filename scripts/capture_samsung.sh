#!/system/bin/sh
# Захват монитора на мониторной прошивке Samsung.
# Использование: capture_samsung.sh <секунд> <файл> <канал>
# Запускать из Magisk service.sh или из root-shell, где есть CAP_NET_ADMIN.
SECS=${1:-60}
OUT=${2:-/data/local/tmp/mon.pcap}
CH=${3:-11}
/system/bin/ip link set wlan0 up 2>/dev/null
/data/local/tmp/wlcmon2 sdump "$SECS" "$OUT" "$CH"
ls -la "$OUT"
