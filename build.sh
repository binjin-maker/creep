#!/bin/bash
# Builds GLOAM for Windows (cross-compile with mingw-w64) and Linux.
# Usage: ./build.sh [win|linux|all]   (default: all)
set -e
cd "$(dirname "$0")"
TARGET=${1:-all}
DEPS=${DEPS:-$PWD/deps}
RAYLIB_TAG=5.5

if [ ! -d "$DEPS/raylib/src" ]; then
  mkdir -p "$DEPS"
  git clone --depth 1 --branch $RAYLIB_TAG https://github.com/raysan5/raylib "$DEPS/raylib"
fi
R=$DEPS/raylib/src
SRCS="rcore rshapes rtextures rtext rmodels raudio rglfw utils"

build_raylib() { # cc ar outdir extraflags
  mkdir -p "$3"
  if [ -f "$3/libraylib.a" ]; then return; fi
  for s in $SRCS; do $1 -c $R/$s.c -O2 -DPLATFORM_DESKTOP -DGRAPHICS_API_OPENGL_33 -I$R -I$R/external/glfw/include $4 -o "$3/$s.o"; done
  $2 rcs "$3/libraylib.a" "$3"/*.o
}

python3 tools/embed.py src/assets_embed.c assets/sfx/*.ogg assets/fonts/Rajdhani-SemiBold.ttf assets/fonts/Rajdhani-Bold.ttf assets/icon/gloam_256.png
mkdir -p build
WARN="-Wall -Wno-unused-function -Wno-missing-braces -Wno-unused-variable -Wno-format-truncation"

if [ "$TARGET" = "linux" ] || [ "$TARGET" = "all" ]; then
  build_raylib gcc ar "$DEPS/build_linux" "-D_GNU_SOURCE -D_GLFW_X11 -fPIC"
  gcc -O2 -std=gnu11 $WARN src/main.c -I$R -L"$DEPS/build_linux" -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 -o build/gloam
  echo "built build/gloam"
fi

if [ "$TARGET" = "win" ] || [ "$TARGET" = "all" ]; then
  build_raylib x86_64-w64-mingw32-gcc x86_64-w64-mingw32-ar "$DEPS/build_win" ""
  x86_64-w64-mingw32-windres assets/icon/gloam.rc -O coff -o build/gloam_res.o
  x86_64-w64-mingw32-gcc -O2 -std=gnu11 $WARN src/main.c build/gloam_res.o -I$R -L"$DEPS/build_win" \
    -lraylib -lopengl32 -lgdi32 -lwinmm -lwininet -static -mwindows -o build/Gloam.exe
  x86_64-w64-mingw32-strip build/Gloam.exe
  echo "built build/Gloam.exe"
fi
