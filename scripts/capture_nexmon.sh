#!/system/bin/sh
# Захват через nexmon + LD_PRELOAD-шим (мониторное переключение 0x613).
# Использование: capture_nexmon.sh <секунд> <файл> <chanspec hex>
SECS=${1:-60}
OUT=${2:-/data/local/tmp/nx.pcap}
CH=${3:-0x100B}
/system/bin/ip link set wlan0 up 2>/dev/null
/data/local/tmp/wlcmon2 monup "$CH"
LD_PRELOAD=/system/lib64/libnexmon.so /system/bin/airodump-ng --output-format pcap -w "$OUT" wlan0 &
P=$!
sleep "$SECS"
kill $P 2>/dev/null
