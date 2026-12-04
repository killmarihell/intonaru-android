#!/bin/sh
# Confere o lado Android SEM SDK: compila o Java contra imitacoes das classes e roda a ponte JNI na JVM do PC.
# Uso (na raiz do projeto): sh host/android-check/run.sh
set -e
ROOT=$(pwd); C=$ROOT/host/android-check; W=$ROOT/build/android-check; rm -rf $W; mkdir -p $W/inc/android $W/stubs $W/out $W/hdr
J=$ROOT/android/app/src/main/java/br/mjcdn/intonarumori
JH=$(dirname $(dirname $(readlink -f $(which javac))))
cp $C/bitmap.h $W/inc/android/
(cd $W/stubs && python3 $C/stubs_gen.py)
javac -d $W/out $(find $W/stubs/src -name '*.java') $J/*.java $C/T.java
javac -h $W/hdr -d $W/out -cp $W/out $J/Native.java
gcc -shared -fPIC -O1 -g -std=gnu11 -Wall -include $W/hdr/br_mjcdn_intonarumori_Native.h -I$W/inc -I$JH/include -I$JH/include/linux -Icore \
    android/app/src/main/cpp/jni.c $C/bmp.c core/*.c -lm -lpthread -o $W/libintonarumori.so
java -Xcheck:jni -Djava.library.path=$W -cp $W/out br.mjcdn.intonarumori.T $W/data
