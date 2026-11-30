#!/bin/sh
# Сборка APK без Android Studio: нужны Android SDK (build-tools 34, platform android-34),
# java (JRE достаточно) и ecj.jar (https://repo1.maven.org/maven2/org/eclipse/jdt/ecj/3.33.0/ecj-3.33.0.jar).
set -e
SDK="${ANDROID_SDK:-$HOME/android-sdk}"
BT="$SDK/build-tools/34.0.0"
PLAT="$SDK/platforms/android-34/android.jar"
cd "$(dirname "$0")"
"$BT/aapt2" link -o base.apk --manifest AndroidManifest.xml -I "$PLAT" \
  --min-sdk-version 24 --target-sdk-version 34
rm -rf classes dexout && mkdir classes dexout
java -jar ecj.jar -1.8 -nowarn -cp "$PLAT" -d classes $(find src -name "*.java")
"$BT/d8" --min-api 28 --lib "$PLAT" --output dexout $(find classes -name "*.class")
cp base.apk u.apk && zip -q -j u.apk dexout/classes.dex
"$BT/zipalign" -f 4 u.apk a.apk
[ -f debug.keystore ] || keytool -genkeypair -keystore debug.keystore -storepass android \
  -keypass android -alias androiddebugkey -keyalg RSA -keysize 2048 -validity 10000 \
  -dname "CN=Android Debug,O=Android,C=US"
"$BT/apksigner" sign --ks debug.keystore --ks-pass pass:android --key-pass pass:android \
  --out s10ctl.apk a.apk
echo "built: app/s10ctl.apk"
