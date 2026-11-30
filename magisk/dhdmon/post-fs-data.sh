#!/system/bin/sh
# Load Samsung monitor firmware instead of the default STA firmware.
# Driver appends _b1 itself, so the value must be without the suffix.
D=/sys/module/dhd/parameters/firmware_path
[ -e "$D" ] || exit 0
chmod 666 "$D" 2>/dev/null
echo -n bcmdhd_mon.bin > "$D"
