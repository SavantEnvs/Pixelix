#!/usr/bin/env bash
#
# mayhem/build.sh — builds (1) the sanitized fuzz harnesses (+ -standalone reproducers) and
# (2) the project's own Unity tests with NORMAL flags (run by mayhem/test.sh).
#
# Pixelix is a PlatformIO/ESP32 firmware; its `env:test` is a native host build. PlatformIO is not
# available (and needs the network), so this compiles the same library sources `env:test` uses
# straight with clang++, with the same defines. Third-party deps (ArduinoJson, PNGdec, mufonts,
# Unity) come from /opt/toolchains/deps (see mayhem/Dockerfile), so the build runs offline.
set -euo pipefail

[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

DEPS=/opt/toolchains/deps
AJ=$DEPS/ArduinoJson-6.21.6/src/src
PNG=$DEPS/PNGdec-1.1.6/src/src
MUF=$DEPS/mufonts-0.2.0/src/src
UNITY=$DEPS/Unity-2.6.0/src/src

cd "$SRC"
OUT="$SRC/out/fuzz"          # `out` is gitignored upstream, so a `git clean -ffdX` removes it
TOUT="$SRC/out/test"
mkdir -p "$OUT" "$TOUT"

# Include path: every host-buildable library's src/ (the ESP32 hardware drivers are left out).
INC=""
for d in lib/*/src; do
  case "$d" in lib/HalEsp32/*|lib/HalHub75Esp32/*|lib/HalTftDisplay/*|lib/RtcDrv/*|lib/Sensors/*) continue;; esac
  INC="$INC -I$SRC/$d"
done
INC="$INC -I$SRC/lib/libwebp/libwebp -I$SRC/lib/libwebp/libwebp/src -I$AJ -I$PNG -I$MUF -I$SRC/lib/Os/src/native -I$SRC/test/common"

# Same defines as platformio.ini [env:test].
DEFS="-DNATIVE -DPROGMEM= -DCONFIG_MELODY_SERVICE_ENABLE=0 -DCONFIG_LED_MATRIX_WIDTH=32U -DCONFIG_LED_MATRIX_HEIGHT=8U
 -DARDUINOJSON_ENABLE_ARDUINO_STRING=1 -DARDUINOJSON_ENABLE_PROGMEM=0 -DCONFIG_IMAGE_FORMAT_PNG_ENABLE=1
 -DCONFIG_IMAGE_FORMAT_WEBP_ENABLE=1 -DWEBP_REDUCE_SIZE -DWEBP_REDUCE_CSP -DWEBP_DISABLE_STATS -pthread"
DEFS=$(echo $DEFS)   # flatten to one line

CXXSRCS="
 $(ls lib/YAWidgets/src/*.cpp)
 lib/ArduinoNative/src/Arduino.cpp lib/ArduinoNative/src/FS.cpp lib/ArduinoNative/src/Print.cpp
 lib/ArduinoNative/src/HostCompat.cpp lib/ArduinoNative/src/ConsoleCompat.cpp lib/ArduinoNative/src/HardwareSerial.cpp
 lib/Logging/src/Logging.cpp lib/Logging/src/LogSinkPrinter.cpp lib/Fonts/src/Fonts.cpp
 $(ls lib/YAGfx/src/*.cpp)
 lib/Utilities/src/Util.cpp lib/MelodyService/src/RTTTL.cpp lib/MelodyService/src/MelodyService.cpp
 lib/ArduinoNative/src/Preferences.cpp $(ls lib/SettingsService/src/*.cpp)
 lib/HalNative/src/esp32-hal-psram.cpp
 lib/DDPPlugin/src/DDPServer.cpp lib/AsyncUdpNative/src/AsyncUDP.cpp lib/AsyncUdpNative/src/AsyncUdpLoop.cpp lib/ArduinoNative/src/IPAddress.cpp
 lib/IconTextPlugin/src/IconTextPlugin.cpp lib/IconTextPlugin/src/internal/View.cpp lib/Views/src/ViewConfig.cpp lib/Views/src/layout/IconTextView32x8.cpp lib/Utilities/src/FileSystem.cpp lib/Utilities/src/FileUtil.cpp lib/Utilities/src/JsonFile.cpp
 $PNG/PNGdec.cpp"
CSRCS="
 $(ls lib/libwebp/libwebp/src/dec/*.c lib/libwebp/libwebp/src/demux/*.c lib/libwebp/libwebp/src/dsp/*.c lib/libwebp/libwebp/src/utils/*.c |
     grep -v -E 'dsp/.*enc.*\.c|dsp/cost|dsp/ssim|bit_writer_utils|huffman_encode_utils|quant_levels_utils')
 $PNG/adler32.c $PNG/crc32.c $PNG/infback.c $PNG/inffast.c $PNG/inflate.c $PNG/inftrees.c $PNG/zutil.c"

# build_lib <objdir> <archive> <compile flags...> : compile everything into one static archive (idempotent).
build_lib() {
  local objdir="$1" archive="$2"; shift 2
  mkdir -p "$objdir"
  {
    for f in $CXXSRCS; do echo "$CXX -std=c++17 $* $DEFS $INC -c $f -o $objdir/$(echo "$f" | tr '/' '_').o"; done
    # PNGdec's bundled zlib (inflate.c) does misaligned 32-bit stores by design; that one UBSan check
    # (alignment) is relaxed for those third-party objects only. ASan and the rest of UBSan stay halting.
    for f in $CSRCS;   do relax=""; case "$f" in $PNG/*) relax="-fno-sanitize=alignment";; esac
                          echo "$CC $* $relax $DEFS -I$SRC/lib/libwebp/libwebp -I$SRC/lib/libwebp/libwebp/src -I$PNG -c $f -o $objdir/$(echo "$f" | tr '/' '_').o"; done
  } | xargs -P "$MAYHEM_JOBS" -I{} bash -c '{}'
  rm -f "$archive"
  ar rcs "$archive" "$objdir"/*.o
}

# ---- 1) fuzz build: project compiled with sanitizers + coverage, DWARF 3 -------------------------
COV=""
[ -n "$SANITIZER_FLAGS" ] && COV="-fsanitize=fuzzer-no-link"
build_lib "$OUT/obj" "$OUT/libpixelix.a" -O1 $SANITIZER_FLAGS $COV $DEBUG_FLAGS -w

$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o "$OUT/lsan_off.o"
$CC  $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/standalone_main.o"

for h in fuzz_bmp fuzz_png fuzz_gif fuzz_webp fuzz_rtttl fuzz_textwidget fuzz_util fuzz_ddp fuzz_icontext; do
  $CXX -std=c++17 -O1 $SANITIZER_FLAGS $COV $DEBUG_FLAGS -w $DEFS $INC -c "mayhem/$h.cpp" -o "$OUT/$h.o"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS -pthread $LIB_FUZZING_ENGINE "$OUT/$h.o" "$OUT/lsan_off.o" "$OUT/libpixelix.a" -o "$SRC/$h"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS -pthread "$OUT/$h.o" "$OUT/lsan_off.o" "$OUT/standalone_main.o" "$OUT/libpixelix.a" -o "$SRC/$h-standalone"
done

# ---- 2) test build: the project's own Unity tests, NORMAL flags --------------------------------
build_lib "$TOUT/obj" "$TOUT/libpixelix.a" -O1 $COVERAGE_FLAGS -w
$CC -O1 -w -I"$UNITY" -DUNITY_INCLUDE_DOUBLE=0 -c "$UNITY/unity.c" -o "$TOUT/unity.o"
# Every host-buildable upstream suite (all 29 test/test_*), not a subset.
for d in test/test_*; do
  t=${d#test/test_}
  $CXX -std=c++17 -O1 -w $COVERAGE_FLAGS $DEFS $INC -I"$UNITY" "$d"/*.cpp test/common/TestLogger.cpp \
       "$TOUT/unity.o" "$TOUT/libpixelix.a" -o "$TOUT/test_$t" 2>&1 | grep -E 'error|undefined' | head -20 || true
  [ -x "$TOUT/test_$t" ] || { echo "test build failed: $t" >&2; exit 1; }
done
