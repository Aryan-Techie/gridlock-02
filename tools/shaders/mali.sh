#!/bin/bash
# What a shader costs on the graphics chips of phones, told by the open compiler for Mali chips (Mesa's panfrost). Needs no phone, no account and no GitHub. The first call fetches its source from
# Ubuntu's own archive and builds it in work/mali: four minutes on four cores, 2 GB. After that all shaders of the game take a minute, one of them no time at all.
#   bash tools/shaders/mali.sh             every shader of the game at LOW as the owner's phone gets it, those of the phone's renderer, and of the looks of the speed test
#   bash tools/shaders/mali.sh folder      every pair name.vert, name.frag in there: for trying things out before they are in the game
#   ... -c g610,g57,g52     for these chips. g610 is asked if nothing is said: nearest relative of the owner's G615 that Mesa knows. g57 is in most weak phones, g52 in older ones
#   ... -k wall,look        only shaders with one of these words in their name; phone: those of the phone's renderer
#   ... -m 120              ends with 1 if a shader for points has more steps than this, needs more than 32 registers, or spills
#   ... -l                  holds the phone's renderer against the limits of its design, those at the top of mali.py
# How to read the table: mali.py. Mesa is not Arm's own compiler. It is right about what is long and what is short; malioc.py asks Arm's, where that may be had.
cd "$(dirname "$0")/../.." || exit 1
M=${MALI:-$PWD/work/mali} chips=g610 folder= more=()
while [ $# -gt 0 ]; do case $1 in -c) chips=$2; shift ;; -k | -m) more+=("$1" "$2"); shift ;; -l) more+=(-l) ;; *) folder=$1 ;; esac; shift; done
build() {
  set -e
  . /etc/os-release
  mkdir -p "$M/apt/lists/partial" "$M/src" "$M/mesa"
  echo "deb-src http://archive.ubuntu.com/ubuntu $VERSION_CODENAME-updates main universe" > "$M/apt/list"
  O=(-o "Dir::Etc::sourcelist=$M/apt/list" -o Dir::Etc::sourceparts=- -o "Dir::State::lists=$M/apt/lists" -o APT::Sandbox::User=root)
  apt-get "${O[@]}" update; (cd "$M/src"; ls mesa_*.orig.tar.xz || apt-get "${O[@]}" source --download-only mesa)
  tar -xJf "$M"/src/mesa_*.orig.tar.xz -C "$M/mesa" --strip-components=1
  S=; [ "$(id -u)" = 0 ] || S=sudo
  DEBIAN_FRONTEND=noninteractive $S apt-get install -y --no-install-recommends clang libclc-18-dev llvm-18-dev libclang-18-dev libclang-cpp18-dev llvm-spirv-18 libllvmspirvlib-18-dev python3-venv bison flex ninja-build \
    libdrm-dev libexpat1-dev zlib1g-dev libzstd-dev libelf-dev spirv-tools spirv-headers glslang-tools pkg-config libudev-dev
  python3 -m venv "$M/venv"; . "$M/venv/bin/activate"; pip install -q 'meson>=1.4' mako pyyaml ply packaging
  CC=clang CXX=clang++ meson setup --wipe "$M/build" "$M/mesa" --prefix="$M/inst" --libdir=lib --buildtype=release -Dplatforms= -Dgallium-drivers=panfrost -Dvulkan-drivers= -Dglx=disabled -Degl=enabled \
    -Dgbm=enabled -Dgles1=disabled -Dgles2=enabled -Dllvm=enabled -Dtools=drm-shim -Dvideo-codecs= -Dgallium-va=disabled -Dglvnd=disabled -Dlmsensors=disabled -Dlibunwind=disabled
  nice ninja -C "$M/build" install
}
if [ ! -f "$M/inst/lib/libpanfrost_noop_drm_shim.so" ]; then
  echo "building the compiler, some four minutes ..." >&2; mkdir -p "$M"
  (build) > "$M/build.log" 2>&1 || { tail -5 "$M/build.log"; echo "it could not be built, see $M/build.log"; exit 1; }
fi
if [ ! "$M/ask" -nt tools/shaders/mali_ask.c ]; then clang -O1 -Wall tools/shaders/mali_ask.c -o "$M/ask" -I"$M/inst/include" -L"$M/inst/lib" -lEGL -lGLESv2 -Wl,-rpath-link,"$M/inst/lib" || exit 1; fi
if [ -z "$folder" ]; then
  folder=work/texts; rm -rf work/texts; mkdir -p work
  for one in "" 1; do
    LAB_ES=1 LAB_TIER=0 LAB_SIZE=64x64 LIBGL_ALWAYS_SOFTWARE=1 GRIDLOCK_PHONE=$one GRIDLOCK_EXT=docs/reports/phone/gl-extensions-of-the-phone.txt bash tools/lab/lab.sh shaders "$folder" > "$M/texts.log" 2>&1 || { tail -5 "$M/texts.log"; exit 1; }
  done
fi
bad=0
for c in ${chips//,/ }; do
  case $c in g610) id=0xa807 ;; g57) id=0x9091 ;; g52) id=0x7402 ;; *) echo "chips: g610, g57, g52"; exit 1 ;; esac
  # a stand-in for the kernel says that such a chip is there, so the driver compiles for it; nothing is ever drawn
  env PAN_GPU_ID=$id BIFROST_MESA_DEBUG=shaderdb EGL_PLATFORM=surfaceless MESA_SHADER_CACHE_DISABLE=true MESA_GLES_VERSION_OVERRIDE=3.2 EGL_LOG_LEVEL=fatal LD_LIBRARY_PATH="$M/inst/lib" \
    LD_PRELOAD="$M/inst/lib/libpanfrost_noop_drm_shim.so" "$M/ask" "$folder" 2>&1 | python3 -I tools/shaders/mali.py "${more[@]}" || bad=1
done
exit $bad
