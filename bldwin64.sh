#!/usr/bin/env bash
# -----------------------------------------------------------
# Windows x64-only build, for Git Bash. Same steps as bldwin64.bat:
# keep the two in step.
#
# RUN THIS SCRIPT FROM INSIDE THE PLUGIN DIRECTORY:  bash bldwin64.sh
#
# OpenCPN x64: OCPN_ROOT64, default ../opencpn_64
# wxWidgets 3.4.0 x64: WX_ROOT64, default $OCPN_ROOT64/cache/wxWidgets-3.4.0
#   (downloaded by opencpn_64/buildwin/win_deps_x64.bat)
# Creates tarball with metadata.xml injected
# Copies x64 DLL/PDB to the opencpn_64 runtime
# -----------------------------------------------------------
set -o pipefail

fail() {
  echo "ERROR: $*" >&2
  exit 1
}

check() {
  [ -f "$1" ] || fail "FILE MISSING: $1"
  echo "FILE EXISTS: $1"
}

command -v cygpath >/dev/null || fail "run this from Git Bash on Windows"

# -----------------------------------------------------------
# Plugin paths
# -----------------------------------------------------------
PLUGIN_ROOT=$PWD
PLUGIN_NAME=$(basename "$PLUGIN_ROOT")
BUILD64=$PLUGIN_ROOT/build64
[ -f "$PLUGIN_ROOT/CMakeLists.txt" ] || fail "no CMakeLists.txt in $PLUGIN_ROOT"

# -----------------------------------------------------------
# OpenCPN x64 root and wxWidgets - must match the wxWidgets OpenCPN uses
# -----------------------------------------------------------
OCPN_ROOT64=$(cygpath -au "${OCPN_ROOT64:-$PLUGIN_ROOT/../opencpn_64}")
WX_ROOT64=$(cygpath -au "${WX_ROOT64:-$OCPN_ROOT64/cache/wxWidgets-3.4.0}")
WX_LIB=$WX_ROOT64/lib/vc14x_x64_dll
OCPN_BUILD64=$OCPN_ROOT64/build/RelWithDebInfo/plugins
[ -f "$WX_LIB/wxmsw34u_core.lib" ] || fail "wxWidgets 3.4 x64 not found in $WX_LIB"
export PATH="$WX_LIB:$PATH"

# Package naming: wx34 / msvc-64. Overrides any machine-wide WX_VER.
export WX_VER=34
export OCPN_ARCH=64

echo "Plugin detected: $PLUGIN_NAME"
echo "PLUGIN_ROOT: $PLUGIN_ROOT"
echo "Win64 destination: $OCPN_BUILD64"

# -----------------------------------------------------------
# Only build64 is removed; build belongs to the Win32 build
# -----------------------------------------------------------
if [ -d "$BUILD64" ]; then
  echo "Removing existing x64 build directory..."
  rm -rf "$BUILD64" || fail "could not remove $BUILD64"
fi
mkdir "$BUILD64" && cd "$BUILD64" || fail "could not create $BUILD64"
LOG=$BUILD64/OUTPUT.TXT

echo "Configuring x64 build..."
cmake -G "Visual Studio 17 2022" -T v143 -A x64 \
  -DwxWidgets_ROOT_DIR="$(cygpath -m "$WX_ROOT64")" \
  -DwxWidgets_LIB_DIR="$(cygpath -m "$WX_LIB")" \
  -DwxWidgets_CONFIGURATION=mswu \
  -DOCPN_TARGET=MSVC \
  -DWEATHER_ROUTING_STANDALONE_API=ON \
  .. >>"$LOG" 2>&1 || fail "CMake configure failed, see $LOG"

echo "Building x64 plugin (RelWithDebInfo)..."
cmake --build . --config RelWithDebInfo >>"$LOG" 2>&1 \
  || fail "x64 build failed, see $LOG"
check "RelWithDebInfo/$PLUGIN_NAME.dll"
check "RelWithDebInfo/$PLUGIN_NAME.pdb"

echo "Running CPack for x64 Target Package..."
cmake --build . --config RelWithDebInfo --target package >>"$LOG" 2>&1 \
  || fail "CPack packaging failed, see $LOG"

# -----------------------------------------------------------
# Inject metadata.xml into the tarball
# -----------------------------------------------------------
XML_FILE=
TARBALL=
for f in "$PLUGIN_NAME"-*.xml; do XML_FILE=$f; done
for f in "$PLUGIN_NAME"-*.tar.gz; do TARBALL=$f; done
check "$XML_FILE"
check "$TARBALL"

echo "Injecting metadata.xml into $TARBALL"
rm -rf repack
mkdir repack || fail "x64 tarball repack failed"
tar -xzf "$TARBALL" -C repack || fail "x64 tarball repack failed"

PLUGIN_DIR=
for d in repack/*"$PLUGIN_NAME"*/; do
  [ -d "$d" ] && PLUGIN_DIR=$(basename "$d")
done
[ -n "$PLUGIN_DIR" ] || fail "x64 plugin directory not found in $TARBALL"

cp "$XML_FILE" repack/metadata.xml || fail "x64 tarball repack failed"
tar -cf - -C repack metadata.xml "$PLUGIN_DIR" | gzip -c >"$TARBALL.new" \
  || fail "x64 tarball repack failed"
mv -f "$TARBALL.new" "$TARBALL" || fail "x64 tarball repack failed"
rm -rf repack
echo "X64 tarball repack complete."

# -----------------------------------------------------------
# Copy x64 DLL + PDB to the x64 OpenCPN runtime
# -----------------------------------------------------------
echo "Copying x64 DLL + PDB to OpenCPN-x64 runtime..."
[ -d "$OCPN_BUILD64" ] || fail "OpenCPN plugins folder not found: $OCPN_BUILD64"
for ext in dll pdb; do
  cp "RelWithDebInfo/$PLUGIN_NAME.$ext" "$OCPN_BUILD64/" \
    || fail "could not copy $PLUGIN_NAME.$ext to $OCPN_BUILD64 - is OpenCPN running?"
  check "$OCPN_BUILD64/$PLUGIN_NAME.$ext"
done
echo "X64 plugin deployed."

echo
echo "X64 BUILD COMPLETE"
