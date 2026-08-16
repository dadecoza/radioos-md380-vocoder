#!/usr/bin/env bash
set -euo pipefail

readonly firmware_size=994304
readonly firmware_sha=c0351f250a834660641bca3b06be931c80cc1ed0ef808356c550b99cd0f4c632
readonly core_size=131072
readonly core_sha=d40398183e9aa8db6288a62d9a0e0c233cb143ef5633680abd829cc03c719f66
readonly remote_dir=/data/local/tmp/rmdv-bq268-probe
readonly remote_probe="$remote_dir/rmdv_probe"
readonly remote_firmware="$remote_dir/D002.032.bin"
readonly remote_core="$remote_dir/d02032-core.img"

usage() {
    cat <<'EOF'
Usage: ./tools/run_bq268_probe.sh /path/to/D002.032.bin /path/to/d02032-core.img

Builds the API-27 armeabi-v7a native probe, validates the operator-supplied
images, transfers them temporarily, encodes silence, and benchmarks 100 frames.
Set ANDROID_SERIAL when more than one adb device is visible.
EOF
}

die() { printf 'error: %s\n' "$*" >&2; exit 1; }
need() { command -v "$1" >/dev/null 2>&1 || die "required command not found: $1"; }

if [[ ${1:-} == --help || ${1:-} == -h ]]; then usage; exit 0; fi
[[ $# -eq 2 ]] || { usage >&2; exit 2; }
readonly firmware_path=$1
readonly core_path=$2
[[ -f $firmware_path ]] || die "firmware file not found: $firmware_path"
[[ -f $core_path ]] || die "core image not found: $core_path"

need adb
need cmake
need wc
if command -v sha256sum >/dev/null 2>&1; then
    hash_file() { sha256sum "$1" | awk '{print $1}'; }
elif command -v shasum >/dev/null 2>&1; then
    hash_file() { shasum -a 256 "$1" | awk '{print $1}'; }
else
    die "required command not found: sha256sum or shasum"
fi
need awk

script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
readonly source_dir=$(cd -- "$script_dir/.." && pwd)

find_ndk() {
    local candidate latest sdk_root
    for candidate in "${ANDROID_NDK_HOME:-}" "${ANDROID_NDK_ROOT:-}"; do
        [[ -n $candidate && -f $candidate/build/cmake/android.toolchain.cmake ]] && {
            printf '%s\n' "$candidate"; return 0;
        }
    done
    for sdk_root in "${ANDROID_SDK_ROOT:-}" "${ANDROID_HOME:-}" \
        "$HOME/Android/Sdk" "$HOME/Library/Android/sdk"; do
        [[ -d $sdk_root/ndk ]] || continue
        latest=$(find "$sdk_root/ndk" -mindepth 1 -maxdepth 1 -type d \
            -print | sort -V | tail -n 1)
        [[ -n $latest && -f $latest/build/cmake/android.toolchain.cmake ]] && {
            printf '%s\n' "$latest"; return 0;
        }
    done
    return 1
}
readonly ndk_dir=$(find_ndk) || die "Android NDK not found"

adb_args=()
[[ -n ${ANDROID_SERIAL:-} ]] && adb_args=(-s "$ANDROID_SERIAL")
mapfile -t devices < <(adb devices | awk 'NR > 1 && $2 == "device" {print $1}')
if [[ -n ${ANDROID_SERIAL:-} ]]; then
    [[ " ${devices[*]} " == *" $ANDROID_SERIAL "* ]] ||
        die "ANDROID_SERIAL=$ANDROID_SERIAL is not a connected adb device"
elif [[ ${#devices[@]} -ne 1 ]]; then
    die "expected exactly one adb device; found ${#devices[@]} (set ANDROID_SERIAL)"
fi

abi=$({ adb "${adb_args[@]}" shell getprop ro.product.cpu.abilist32; \
        adb "${adb_args[@]}" shell getprop ro.product.cpu.abi; } | tr -d '\r')
[[ $abi == *armeabi-v7a* ]] || die "device does not report armeabi-v7a (reported: $abi)"

[[ $(wc -c < "$firmware_path" | tr -d ' ') == "$firmware_size" ]] ||
    die "D002.032.bin must be exactly $firmware_size bytes"
[[ $(hash_file "$firmware_path") == "$firmware_sha" ]] ||
    die "D002.032.bin SHA-256 is not supported"
[[ $(wc -c < "$core_path" | tr -d ' ') == "$core_size" ]] ||
    die "d02032-core.img must be exactly $core_size bytes"
[[ $(hash_file "$core_path") == "$core_sha" ]] ||
    die "d02032-core.img SHA-256 is not supported"

readonly build_dir="$source_dir/build-bq268-android"
cmake -S "$source_dir" -B "$build_dir" \
    -DCMAKE_TOOLCHAIN_FILE="$ndk_dir/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=armeabi-v7a -DANDROID_PLATFORM=android-27 \
    -DANDROID_STL=c++_static -DRMDV_BACKEND=NATIVE_ARMV7 \
    -DBUILD_TESTING=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build "$build_dir" --target rmdv_probe -j2

cleanup_remote() {
    adb "${adb_args[@]}" shell rm -f -- "$remote_firmware" "$remote_core" \
        "$remote_probe" >/dev/null 2>&1 || true
    adb "${adb_args[@]}" shell rmdir -- "$remote_dir" >/dev/null 2>&1 || true
}
trap cleanup_remote EXIT
adb "${adb_args[@]}" shell mkdir -p -- "$remote_dir"
adb "${adb_args[@]}" push "$build_dir/rmdv_probe" "$remote_probe" >/dev/null
adb "${adb_args[@]}" push "$firmware_path" "$remote_firmware" >/dev/null
adb "${adb_args[@]}" push "$core_path" "$remote_core" >/dev/null
adb "${adb_args[@]}" shell chmod 700 "$remote_probe"

printf 'Single-frame result:\n'
silence_result=$(adb "${adb_args[@]}" shell "$remote_probe" \
    "$remote_firmware" "$remote_core" | tr -d '\r')
printf '%s\n' "$silence_result"
[[ $silence_result == ambe=bbea81724272006a6f$'\n'* ]] ||
    die "native silence output does not match the Dynarmic reference"
printf 'Deterministic-frame equivalence result:\n'
fixture_result=$(adb "${adb_args[@]}" shell "$remote_probe" --deterministic \
    "$remote_firmware" "$remote_core" | tr -d '\r')
printf '%s\n' "$fixture_result"
[[ $fixture_result == ambe=99cca3708fae5deaab$'\n'* ]] ||
    die "native deterministic output does not match the Dynarmic reference"
printf '100-frame benchmark:\n'
adb "${adb_args[@]}" shell "$remote_probe" --benchmark 100 \
    "$remote_firmware" "$remote_core"
