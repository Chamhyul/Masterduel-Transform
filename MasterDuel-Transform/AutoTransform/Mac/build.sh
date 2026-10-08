#!/bin/bash
# Build script for AutoTransform plugin
# Builds without Xcode IDE, using clang++, metal, and Rez directly

set -e

# Paths
PROJ_DIR="$(cd "$(dirname "$0")/.." && pwd)"
WORKSPACE_DIR="$(cd "$PROJ_DIR/../.." && pwd)"

# Resolve shared SDK paths from the workspace root
if [ -d "$WORKSPACE_DIR/local_sdk/AdobeAfterEffectsSDK_26.5_MacOS/Examples" ]; then
    AE_SDK_DIR="$WORKSPACE_DIR/local_sdk/AdobeAfterEffectsSDK_26.5_MacOS/Examples"
else
    AE_SDK_DIR="$WORKSPACE_DIR/AdobeAfterEffectsSDK_26.5_MacOS/Examples"
fi

if [ -d "$WORKSPACE_DIR/local_sdk/Premiere Pro 26.0 C++ SDK/Examples" ]; then
    PREM_SDK_DIR="$WORKSPACE_DIR/local_sdk/Premiere Pro 26.0 C++ SDK/Examples"
else
    PREM_SDK_DIR="$WORKSPACE_DIR/Premiere Pro 26.0 C++ SDK/Examples"
fi
BUILD_DIR="${BUILD_DIR:-$PROJ_DIR/build}"
PLUGIN_DIR="$BUILD_DIR/AutoTransform.plugin"
CONTENTS_DIR="$PLUGIN_DIR/Contents"
MACOS_DIR="$CONTENTS_DIR/MacOS"
RESOURCES_DIR="$CONTENTS_DIR/Resources"
METALLIB_DIR="$RESOURCES_DIR/MetalLib"

# SDK path for macOS
SYSROOT="$(xcrun --show-sdk-path)"

echo "=== AutoTransform Universal macOS Build (Metal Enabled) ==="
echo "Project:      $PROJ_DIR"
echo "AE SDK:       $AE_SDK_DIR"
echo "Premiere SDK: $PREM_SDK_DIR"
echo "Sysroot:      $SYSROOT"
echo ""

# Clean
rm -rf "$BUILD_DIR"
mkdir -p "$MACOS_DIR" "$RESOURCES_DIR" "$METALLIB_DIR"

# Object file output directory
OBJ_DIR="$BUILD_DIR/obj"
mkdir -p "$OBJ_DIR"

# --- Step 1: Compile Metal shader (if metal compiler is available) ---
echo "[1/5] Checking Metal compiler..."

if xcrun --find metal >/dev/null 2>&1 && xcrun --find metallib >/dev/null 2>&1; then
    echo "  Compiling Metal shader to metallib..."
    xcrun -sdk macosx metal -c \
        -mmacosx-version-min=11.0 \
        -ffast-math \
        -o "$OBJ_DIR/AutoTransform.air" \
        "$PROJ_DIR/AutoTransform.metal"

    xcrun -sdk macosx metallib \
        -o "$METALLIB_DIR/AutoTransform.metallib" \
        "$OBJ_DIR/AutoTransform.air"

    echo "  Metal library created: $METALLIB_DIR/AutoTransform.metallib"
else
    echo "  Note: 'metal' CLI not present in CommandLineTools."
    echo "  Plugin will use built-in embedded Metal runtime compilation (newLibraryWithSource)."
fi

# --- Step 2: Compile C++ and Objective-C++ sources for both Mac architectures ---
echo "[2/5] Compiling C++ and Objective-C++ sources..."

BASE_FLAGS=(
    -std=c++17
    -ObjC++
    -mmacosx-version-min=11.0
    -O2
    -fvisibility=hidden
    -fvisibility-inlines-hidden
    -isysroot "$SYSROOT"
    -include "$SYSROOT/System/Library/Frameworks/Cocoa.framework/Headers/Cocoa.h"
)

# Flags for CPU / AE plugins
AE_FLAGS=(
    "${BASE_FLAGS[@]}"
    "-I$AE_SDK_DIR/Headers"
    "-I$AE_SDK_DIR/Util"
    "-I$AE_SDK_DIR/Headers/SP"
    "-I$AE_SDK_DIR/Resources"
    "-I$PROJ_DIR"
)

# Release builds omit temporary preset-input file diagnostics.
# Explicit opt-in is available for future host investigations.
if [ "${AT_PRESET_DIAGNOSTICS:-0}" != "1" ]; then
    AE_FLAGS+=("-DAT_DISABLE_PRESET_DIAGNOSTICS")
fi

# Flags for Premiere Pro GPU Filter
GPU_FLAGS=(
    "${BASE_FLAGS[@]}"
    "-I$PREM_SDK_DIR/Headers"
    "-I$PREM_SDK_DIR/Headers/SP"
    "-I$PREM_SDK_DIR/Projects/GPUVideoFilter/Utils"
    "-I$AE_SDK_DIR/Headers"
    "-I$AE_SDK_DIR/Util"
    "-I$AE_SDK_DIR/Headers/SP"
    "-I$AE_SDK_DIR/Resources"
    "-I$PROJ_DIR"
)

ARCHS=(arm64 x86_64)
for arch in "${ARCHS[@]}"; do
    arch_obj_dir="$OBJ_DIR/$arch"
    mkdir -p "$arch_obj_dir"
    clang++ -arch "$arch" "${AE_FLAGS[@]}"  -c "$PROJ_DIR/AutoTransform.cpp"             -o "$arch_obj_dir/AutoTransform.o"
    clang++ -arch "$arch" "${AE_FLAGS[@]}"  -c "$PROJ_DIR/AutoTransform_Update.cpp"      -o "$arch_obj_dir/AutoTransform_Update.o"
    clang++ -arch "$arch" "${AE_FLAGS[@]}"  -c "$PROJ_DIR/AutoTransform_Update_Mac.mm"   -o "$arch_obj_dir/AutoTransform_Update_Mac.o"
    clang++ -arch "$arch" "${AE_FLAGS[@]}"  -c "$PROJ_DIR/AutoTransform_Strings.cpp"     -o "$arch_obj_dir/AutoTransform_Strings.o"
    clang++ -arch "$arch" "${AE_FLAGS[@]}"  -c "$AE_SDK_DIR/Util/AEGP_SuiteHandler.cpp" -o "$arch_obj_dir/AEGP_SuiteHandler.o"
    clang++ -arch "$arch" "${AE_FLAGS[@]}"  -c "$AE_SDK_DIR/Util/MissingSuiteError.cpp" -o "$arch_obj_dir/MissingSuiteError.o"
    clang++ -arch "$arch" "${AE_FLAGS[@]}"  -c "$AE_SDK_DIR/Util/AEFX_SuiteHelper.c"     -o "$arch_obj_dir/AEFX_SuiteHelper.o"
    clang++ -arch "$arch" "${GPU_FLAGS[@]}" -c "$PROJ_DIR/AutoTransform_GPU.mm"          -o "$arch_obj_dir/AutoTransform_GPU.o"
done

echo "  Compiled sources successfully."

# --- Step 3: Link into dynamic library ---
echo "[3/5] Linking..."

for arch in "${ARCHS[@]}"; do
    arch_obj_dir="$OBJ_DIR/$arch"
    clang++ \
        -arch "$arch" \
        -bundle \
        -mmacosx-version-min=11.0 \
        -isysroot "$SYSROOT" \
        -framework Cocoa \
        -framework Metal \
        -o "$arch_obj_dir/AutoTransform" \
        "$arch_obj_dir/AutoTransform.o" \
        "$arch_obj_dir/AutoTransform_Update.o" \
        "$arch_obj_dir/AutoTransform_Update_Mac.o" \
        "$arch_obj_dir/AutoTransform_Strings.o" \
        "$arch_obj_dir/AutoTransform_GPU.o" \
        "$arch_obj_dir/AEGP_SuiteHandler.o" \
        "$arch_obj_dir/MissingSuiteError.o" \
        "$arch_obj_dir/AEFX_SuiteHelper.o"
done
lipo -create "$OBJ_DIR/arm64/AutoTransform" "$OBJ_DIR/x86_64/AutoTransform" \
    -output "$MACOS_DIR/AutoTransform"

echo "  Linked: $MACOS_DIR/AutoTransform"

# --- Step 4: Compile PiPL resource ---
echo "[4/5] Compiling PiPL resource..."

Rez \
    -d __MACH__ \
    -useDF \
    -I "$AE_SDK_DIR/Headers" \
    -I "$AE_SDK_DIR/Resources" \
    "$PROJ_DIR/AutoTransformPiPL.r" \
    -o "$RESOURCES_DIR/AutoTransformPiPL.rsrc"

echo "  PiPL resource created."

# --- Step 5: Create Info.plist & PkgInfo ---
echo "[5/5] Creating bundle metadata..."

# Copy Info.plist (replace variable)
sed 's/$(PRODUCT_BUNDLE_IDENTIFIER)/com.autotransform.premiere/g' \
    "$PROJ_DIR/Mac/AutoTransform.plugin-Info.plist" > "$CONTENTS_DIR/Info.plist"

# Create PkgInfo
echo -n "eFKTFXTC" > "$CONTENTS_DIR/PkgInfo"

echo ""
echo "=== Build Complete ==="
echo "Plugin: $PLUGIN_DIR"
echo ""
echo "To install:"
echo '  sudo cp -R "'$PLUGIN_DIR'" "/Library/Application Support/Adobe/Common/Plug-ins/7.0/MediaCore/"'
echo '  codesign --force --deep --sign - "/Library/Application Support/Adobe/Common/Plug-ins/7.0/MediaCore/AutoTransform.plugin"'
