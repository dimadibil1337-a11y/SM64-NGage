#!/usr/bin/env bash
# Build locally from a personally dumped US cartridge. No copyrighted assets are distributed.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
cd "$ROOT"
if [[ $# != 2 ]]; then
  echo "Usage: $0 /absolute/path/to/own/us-rom.z64 /absolute/path/to/ngagesdk-linux-x64" >&2
  exit 2
fi
ROM="$(realpath "$1")"
SDK="$(realpath "$2")"
test -f "$SDK/ngage-env.sh"
test "$(sha1sum "$ROM" | cut -d' ' -f1)" = 9bef1128717f958171a4afac3ed78ee2bb4e86ce || { echo "Expected a byte-order z64 USA cartridge dump."; exit 1; }
for tool in git cmake ninja python3 gcc g++ make sha1sum; do command -v "$tool" >/dev/null; done
export XDG_CACHE_HOME="$ROOT/cache"
chmod +x "$ROOT/tools/hexdump"
export PATH="$ROOT/tools:$PATH"
source "$SDK/ngage-env.sh"
BASE_REV=bb4840878184f9f27b45a78cb944d55fbad3728c
SDL_REV=3b9070fc1
if [[ ! -d base/.git ]]; then
  git clone --filter=blob:none --no-checkout https://github.com/DrUm78/sm64-port.git base
  git -C base sparse-checkout set --no-cone '/*' '!/sound/' '!/media/' '!/opk/' '!/asm/' '!/rsp/' '!/doxygen/' '!/src/audio/' '/src/audio/*.h' '!/src/pc/audio/'
  git -C base checkout "$BASE_REV"
  git -C base apply "$ROOT/patches/game-port.patch"
fi
test "$(git -C base rev-parse HEAD)" = "$BASE_REV"
cp port/src/{gfx_ngage.c,gfx_soft.c,gfx_pc.c} base/src/pc/gfx/
cp port/src/ngage_silent.c base/src/audio/
cp "$ROM" base/baserom.us.z64
# Never extract sequenced music or sound assets.
python3 - <<'PY'
import json
from pathlib import Path
p=Path("base/assets.json")
data=json.loads(p.read_text())
p.write_text(json.dumps({k:v for k,v in data.items() if not k.startswith("sound/") and not k.startswith("@sound")}))
PY
(cd base && python3 extract_assets.py us)
if [[ ! -d sdl/.git ]]; then
  git clone --filter=blob:none --no-checkout https://github.com/libsdl-org/SDL.git sdl
  git -C sdl sparse-checkout set cmake include src
  git -C sdl checkout "$SDL_REV"
  git -C sdl apply "$ROOT/patches/SDL-window-render.patch"
fi
test "$(git -C sdl rev-parse --short=9 HEAD)" = "$SDL_REV"
cmake -G Ninja -S sdl -B sdl-build -DCMAKE_TOOLCHAIN_FILE="$CMAKE_TOOLCHAIN_FILE" -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TESTS=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
obj=CMakeFiles/SDL3-static.dir/src/render/ngage/SDL_render_ngage.cpp.obj
ninja -C sdl-build "$obj"
mkdir -p build
archive="$ROOT/build/SDL3-static.lib"
cp "$NGAGESDK/sdk/extras/lib/SDL3-static.lib" "$archive"
llvm-ar rcs "$archive" "sdl-build/$obj"
cmake -G Ninja -S port -B build -DCMAKE_TOOLCHAIN_FILE="$CMAKE_TOOLCHAIN_FILE" -DCMAKE_PREFIX_PATH="$NGAGESDK/sdk/extras/lib/cmake" -DCMAKE_BUILD_TYPE=Release
LIBS=$(sed -n 's/^  LINK_LIBRARIES = //p' build/build.ninja | head -1)
LIBS="${LIBS//"$NGAGESDK/sdk/extras/lib/SDL3-static.lib"/"$archive"}"
cd base
build_game() {
  make -j"${JOBS:-8}" VERSION=us TARGET_N64=0 TARGET_FUNKEY=0 TARGET_OD=0 TARGET_RS97=0 ENABLE_SOFTRAST=1 ENABLE_OPENGL=0 NOEXTRACT=1 CC="$NGAGESDK/bin/ngage-cc" LD="$NGAGESDK/bin/ngage-cc" CC_CHECK=true CFLAGS="-O2 -DM_PI=3.14159265358979323846 -fno-fixed-point -D_LANGUAGE_C -DVERSION_US -DF3DEX_GBI_2E -DNO_SEGMENTED_MEMORY -DNON_MATCHING -DAVOID_UB -DENABLE_SOFTRAST -DCONVERT -DNOWUP -Iinclude -Isrc -Isrc/pc/gfx -I. -Ibuild/us_pc -Ibuild/us_pc/include -I$NGAGESDK/sdk/extras/include -fsigned-char -fno-strict-aliasing -fwrapv" LDFLAGS="--uid3=0x1000E941 --stack=65536 --heap=65536,6291456 -s MAIN_COMPAT=0 $LIBS" EXE=build/us_pc/sm64-ngage.exe all
}
build_game
# Match 0.3: update just the three renderer/presentation translation units.
for unit in gfx_soft gfx_pc gfx_ngage; do
  "$NGAGESDK/bin/ngage-cc" -c -O3 -DM_PI=3.14159265358979323846 -fno-fixed-point -D_LANGUAGE_C -DVERSION_US -DF3DEX_GBI_2E -DNO_SEGMENTED_MEMORY -DNON_MATCHING -DAVOID_UB -DENABLE_SOFTRAST -DCONVERT -DNOWUP -Iinclude -Isrc -Isrc/pc/gfx -I. -Ibuild/us_pc -Ibuild/us_pc/include -I"$NGAGESDK/sdk/extras/include" -fsigned-char -fno-strict-aliasing -fwrapv -o "build/us_pc/src/pc/gfx/$unit.o" "src/pc/gfx/$unit.c"
done
build_game

printf '\nPrivate local executable: %s/base/build/us_pc/sm64-ngage.exe\n' "$ROOT"
