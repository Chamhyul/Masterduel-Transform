#!/bin/bash
set -euo pipefail

PRESET_TEST_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORKSPACE_DIR="$(cd "$PRESET_TEST_ROOT/.." && pwd)"
AE_SDK_DIR="$WORKSPACE_DIR/local_sdk/AdobeAfterEffectsSDK_26.5_MacOS/Examples"
PREM_SDK_DIR="$WORKSPACE_DIR/local_sdk/Premiere Pro 26.0 C++ SDK/Examples"
SYSROOT="$(xcrun --show-sdk-path)"
PRESET_TEST_BUILD="$(mktemp -d "${TMPDIR:-/tmp}/autotransform-preset-tests.XXXXXX")"
trap 'rm -rf "$PRESET_TEST_BUILD"' EXIT

PRESET_TEST_EXTRA_FLAGS=(-O0)
if [[ "${PRESET_TEST_SANITIZERS:-0}" == "1" ]]; then
    PRESET_TEST_EXTRA_FLAGS=(-O0 -fsanitize=address,undefined -fno-omit-frame-pointer -g)
fi

clang++ "${PRESET_TEST_EXTRA_FLAGS[@]}" -std=c++17 -x objective-c++ -isysroot "$SYSROOT" \
    -include "$SYSROOT/System/Library/Frameworks/Cocoa.framework/Headers/Cocoa.h" \
    -I"$AE_SDK_DIR/Headers" -I"$AE_SDK_DIR/Headers/SP" \
    -I"$AE_SDK_DIR/Util" -I"$AE_SDK_DIR/Resources" \
    -I"$PREM_SDK_DIR/Headers" -I"$PRESET_TEST_ROOT/AutoTransform" \
    "$PRESET_TEST_ROOT/tests/PresetInteractionTests.cpp" \
    "$PRESET_TEST_ROOT/AutoTransform/AutoTransform_Strings.cpp" \
    "$AE_SDK_DIR/Util/AEGP_SuiteHandler.cpp" \
    "$AE_SDK_DIR/Util/MissingSuiteError.cpp" \
    "$AE_SDK_DIR/Util/AEFX_SuiteHelper.c" \
    -framework Cocoa -o "$PRESET_TEST_BUILD/preset-tests"

"$PRESET_TEST_BUILD/preset-tests"

clang++ "${PRESET_TEST_EXTRA_FLAGS[@]}" -std=c++17 "$PRESET_TEST_ROOT/tests/CPURenderTests.cpp" \
    -o "$PRESET_TEST_BUILD/cpu-tests"
"$PRESET_TEST_BUILD/cpu-tests"
