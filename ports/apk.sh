#!/bin/bash
set -eu
cd build/cross
export JAVA_HOME="$PWD/usr/lib/jvm/java-17-openjdk"
export PATH="$JAVA_HOME/bin:$PWD/android-15:$PATH"
q=6.6.3/android_arm64_v8a
sdk=android-35/android.jar
mkdir -p apk/{classes,res/values,lib/arm64-v8a}
mkdir -p apk/res/drawable-nodpi
cp ../icon.png apk/res/drawable-nodpi/icon.png
cp ../../ports/android/libs.xml apk/res/values/
cp ../../ports/android/style.xml apk/res/values/
cp "$q"/src/android/java/res/values/strings.xml apk/res/values/
aapt2 compile --dir apk/res -o apk/resources.zip
aapt2 link -I "$sdk" --manifest ../../ports/android/AndroidManifest.xml -o apk/unsigned.apk apk/resources.zip
javac --release 11 -cp "$sdk:$q/jar/Qt6Android.jar" -d apk/classes "$q"/src/android/java/src/org/qtproject/qt/android/bindings/*.java
jar cf apk/bindings.jar -C apk/classes .
d8 --min-api 28 --lib "$sdk" --output apk apk/bindings.jar "$q/jar/Qt6Android.jar"
cp "$q"/lib/libQt6{Core,Gui,Widgets}_arm64-v8a.so "$q"/plugins/platforms/*so android-ndk*/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/lib/aarch64-linux-android/libc++_shared.so android/libbluespheres_arm64-v8a.so apk/lib/arm64-v8a/
(cd apk && jar uf unsigned.apk classes.dex lib) 
zipalign -f 4 apk/unsigned.apk apk/aligned.apk
if [[ ! -f apk/debug.jks ]];then keytool -genkeypair -keystore apk/debug.jks -alias bsr -storepass android -keypass android -keyalg RSA -validity 3650 -dname "CN=Blue Spheres Local Test";fi
apksigner sign --ks apk/debug.jks --ks-pass pass:android --out "../BLUE SPHERES RECOMPILED.apk" apk/aligned.apk
apksigner verify --verbose "../BLUE SPHERES RECOMPILED.apk"
