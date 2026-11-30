#!/system/bin/sh
trap "" HUP INT TERM
# Рутирующий демон: читает команды из файла приложения и пишет ответ.
D=/data/media/0/Android/data/org.roofvsfox.s10ctl/files
mkdir -p "$D" 2>/dev/null
chmod 0771 "$D" 2>/dev/null
LOG=/data/local/tmp/s10d.log
rm -f /data/local/tmp/s10cmd.run "$D/cmd.run" 2>/dev/null
echo "s10d started $(date)" > $LOG
while true; do
  if [ -f /data/local/tmp/s10cmd ]; then
    mv /data/local/tmp/s10cmd /data/local/tmp/s10cmd.run 2>/dev/null
    CMD=$(cat /data/local/tmp/s10cmd.run 2>/dev/null)
    echo "cli cmd: $CMD" >> $LOG
    OUT=$(eval /data/local/tmp/s10ctl.sh $CMD 2>&1)
    echo "$OUT" > /data/local/tmp/s10out
    chmod 0666 /data/local/tmp/s10out 2>/dev/null
    rm -f /data/local/tmp/s10cmd.run
  fi
  if [ -f "$D/cmd" ]; then
    mv "$D/cmd" "$D/cmd.run" 2>/dev/null
    CMD=$(cat "$D/cmd.run" 2>/dev/null)
    echo "cmd: $CMD" >> $LOG
    OUT=$(eval /data/local/tmp/s10ctl.sh $CMD 2>&1)
    echo "$OUT" > "$D/out"
    chmod 0666 "$D/out" 2>/dev/null
    rm -f "$D/cmd.run"
  fi
  sleep 1
done
